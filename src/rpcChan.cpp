#include <errno.h>
#include <unistd.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include "rpcChan.h"
#include "rpcHeader.pb.h"
#include "zookeeperUtil.h"
#include "rpcApplication.h"
#include "rpcController.h"
#include "memory"
#include "rpcLogger.h"


std::mutex g_dataMutex;         // 全局互斥锁，用于保护共享数据的线程安全



// 构造函数
RpcChan::RpcChan(bool connectNow) : m_clientfd(-1), m_idx(0){
    if( !connectNow ){
        // 如果不需要立刻连接
        return;
    }

    // 尝试连接服务器, 最多重试 3 次
    auto ret = newConnect(m_ip.c_str(), m_port);
    int cnt = 3;
    while( !ret && cnt-- ){
        ret = newConnect(m_ip.c_str(), m_port);
    }
}


// 析构函数
RpcChan::~RpcChan(){
    if( m_clientfd >= 0 ){
        close( m_clientfd );
    }
}


// RPC调用的核心方法，负责将 rpc 客户端的请求序列化并发送到 rpc 服务端，同时接收服务端的响应
void RpcChan::CallMethod(const ::google::protobuf::MethodDescriptor* method,
                ::google::protobuf::RpcController* controller,
                const ::google::protobuf::Message* request,
                ::google::protobuf::Message* response,
                ::google::protobuf::Closure* done){
    // 如果客户端socket未初始化
    if( m_clientfd == -1 ){
        // 获取服务对象名和方法名
        const google::protobuf::ServiceDescriptor *sd = method->service();
        m_serviceName = sd->name();     // 服务名
        m_methodName = method->name();  // 方法名

        // 客户端需要查询ZooKeeper，找到提供该服务的服务器地址
        ZkClient zkCli;
        zkCli.start();  // 连接ZooKeeper服务器 
        std::string host_data = queryServiceHost(&zkCli, m_serviceName, m_methodName, m_idx);  // 查询服务地址
        m_ip = host_data.substr(0, m_idx);  // 从查询结果中提取IP地址
        std::cout << "ip: " << m_ip << std::endl;
        m_port = atoi(host_data.substr(m_idx + 1, host_data.size() - m_idx).c_str());  // 从查询结果中提取端口号
        std::cout << "port: " << m_port << std::endl;

        // 尝试连接服务器
        auto rt = newConnect(m_ip.c_str(), m_port);
        if (!rt) {
            LOG(ERROR) << "connect server error";  // 连接失败，记录错误日志
            return;
        } else {
            LOG(INFO) << "connect server success";  // 连接成功，记录日志
        }
    } 
    
    // 2. 序列化请求参数
    std::string argsStr;
    if( !request->SerializeToString(&argsStr) ){
        controller->SetFailed("serialize request fail");
        return ;
    }

    // 3. 构建协议头
    rpc::RpcHeader rpcHeader;
    rpcHeader.set_service_name(m_serviceName);
    rpcHeader.set_method_name(m_methodName);
    rpcHeader.set_args_size(argsStr.size());

    std::string rpcHeaderStr;
    if (!rpcHeader.SerializeToString(&rpcHeaderStr)) {
        controller->SetFailed("serialize rpc header error!");
        return;
    }

    // 4. 打包数据发送
    // 格式：[4B Total Len] + [4B Header Len] + [Header] + [Args]
    uint32_t headerSize = rpcHeaderStr.size();
    uint32_t totalLen = 4 + headerSize + argsStr.size(); // TotalLen 包含 HeaderLen(4) + Header + Body
    
    // 转网络字节序
    uint32_t netTotalLen = htonl(totalLen);
    uint32_t netHeaderLen = htonl(headerSize);

    std::string sendRpcStr;
    sendRpcStr.reserve(4 + 4 + headerSize + argsStr.size());
    
    sendRpcStr.append((char*)&netTotalLen, 4);
    sendRpcStr.append((char*)&netHeaderLen, 4);
    sendRpcStr.append(rpcHeaderStr);
    sendRpcStr.append(argsStr);

    // 发送
    if (-1 == send(m_clientfd, sendRpcStr.c_str(), sendRpcStr.size(), 0)) {
        close(m_clientfd);
        m_clientfd = -1; // 重置
        controller->SetFailed("send error");
        return;
    }

    // 5. 接收响应
    // 格式：[4B Total Len] + [Response Data]
    
    // A. 先读4字节长度头
    uint32_t response_len = 0;
    if (recvExact(m_clientfd, (char*)&response_len, 4) != 4) {
        close(m_clientfd);
        m_clientfd = -1;
        controller->SetFailed("recv response length error");
        return;
    }
    response_len = ntohl(response_len); // 转回主机字节序

    // B. 根据长度读取Body
    std::vector<char> recv_buf(response_len);
    if (recvExact(m_clientfd, recv_buf.data(), response_len) != response_len) {
        close(m_clientfd);
        m_clientfd = -1;
        controller->SetFailed("recv response body error");
        return;
    }

    // 6. 反序列化响应
    if (!response->ParseFromArray(recv_buf.data(), response_len)) {
        close(m_clientfd);
        m_clientfd = -1;
        controller->SetFailed("parse response error");
        return;
    }

}

 
// 创建新的socket连接
bool RpcChan::newConnect(const char* ip, uint16_t port){
    int clientfd = socket(PF_INET, SOCK_STREAM, 0);
    if( clientfd == -1 ){
        char errtxt[512] = {0};
        std::cout << "socket error" << strerror_r(errno, errtxt, sizeof(errtxt)) << std::endl;  // 打印错误信息
        LOG(ERROR) << "socket error:" << errtxt;  // 记录错误日志
        return false;
    }

    struct sockaddr_in saddr;
    saddr.sin_family = PF_INET;
    saddr.sin_port = htons(port);
    saddr.sin_addr.s_addr = inet_addr(ip);
    if( connect(clientfd, (struct sockaddr*)&saddr, sizeof(saddr)) == -1 ){
        close(clientfd);
        char errtxt[512] = {0};
        std::cout << "connect error" << strerror_r(errno, errtxt, sizeof(errtxt)) << std::endl;  // 打印错误信息
        LOG(ERROR) << "connect server error" << errtxt;  // 记录错误日志
        return false;
    }
    this->m_clientfd = clientfd;
    return true;
}


// 从ZooKeeper查询服务地址
std::string RpcChan::queryServiceHost(ZkClient* zkclient, std::string serviceName, std::string methodName, int& idx){
    std::string methodPath = "/" + serviceName + "/" + methodName;  // 生成 Zookeeper 路径
    printf("method path: %s\n", methodPath.c_str());

    std::unique_lock<std::mutex> lock( g_dataMutex );   // 加锁
    std::string hostData1 = zkclient->getData( methodPath.c_str() );    // 从 Zookeeper 获取数据
    lock.unlock();

    // 若未找到服务地址
    if( hostData1 == "" ){
        LOG(ERROR) << methodPath + " is not exist!";
        return "";
    }

    idx = hostData1.find(":");    // 查找 IP 和 PORT 的分割符号
    if( idx == -1 ){
        LOG(ERROR) << methodPath + " address is invalid!";
        return " ";
    }
    return hostData1;
}


// 辅助函数: 从文件描述符 fd 中读取 size 个字节到 buf 中
ssize_t RpcChan::recvExact(int fd, char* buf, size_t size){
    size_t totalRead = 0;
    while( totalRead < size ){
        ssize_t ret = recv(fd, buf+totalRead, size-totalRead, 0);
        if( ret == 0 ){             // 对端关闭
            return 0;
        }else if( ret == -1 ){
            if( errno == EINTR )    // 中断信号
                continue;
            return -1;
        }
        totalRead += ret;
    }
    return totalRead;
}