#include "rpcProvider.h"
#include "rpcApplication.h"
#include "rpcLogger.h"
#include "rpcHeader.pb.h"
#include <iostream>



// 析构函数，关闭事件循环
RpcProvider::~RpcProvider(){
    std::cout << "~RpcProvider()" << std::endl;
    this->m_eventLoop.quit();
}
 
 
// 注册protobuf服务对象，将服务对象添加到服务映射表中
void RpcProvider::notifyService(google::protobuf::Service* service){
     
    ServiceInfo serviceInfo;    // 保存客户端想要调用的服务对象和方法

    // GetDescriptor() 方法会返回 protobuf 生成的服务类的描述信息（ServiceDescriptor）
    const google::protobuf::ServiceDescriptor* psd = service->GetDescriptor();

    std::string serviceName = psd->name();      // 获取服务的名字
    int methodCount = psd->method_count();      // 获取服务端对象service的方法数量
    std::cout << "service_name=" << serviceName << std::endl;  // 打印服务名

    for(int i = 0; i<methodCount; i++){
        const google::protobuf::MethodDescriptor* pmd = psd->method(i);
        std::string methodName = pmd->name();
        std::cout << "methodName = " << methodName << std::endl;
        serviceInfo.method_map.emplace(methodName, pmd);  // 将方法名和方法描述符存入map
    }
    serviceInfo.service = service;  // 保存服务对象
    m_serviceMap.emplace(serviceName, serviceInfo);  // 将服务信息存入服务map
}


// 启动 rpc 服务，将服务注册到 zookeeper 中等待客户端连接 
void RpcProvider::Run(){
    // 读取配置文件中的 RPC 服务器 IP 和 PORT 
    std::string ip = RpcApplication::getInstance().getConfig().load("rpcserverip");
    int port = atoi( RpcApplication::getInstance().getConfig().load("rpcserverport").c_str() );

    // 使用 muduo 库, 创建地址对象
    muduo::net::InetAddress addr(ip, port);

    // 创建 TcpServer 对象, 给这个 TCP 服务器起一个 名字，主要用于 日志输出和调试
    std::shared_ptr<muduo::net::TcpServer> server = std::make_shared<muduo::net::TcpServer>(&m_eventLoop, addr, "RpcProvider");

    // 绑定连接回调和消息回调, 分离网络连接业务和消息处理业务
    server->setConnectionCallback( std::bind(&RpcProvider::onConnection, this, std::placeholders::_1) );
    server->setMessageCallback( std::bind(&RpcProvider::onMessage, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3) );

    // 设置muduo库线程数量
    server->setThreadNum(4);

    // 将当前RPC节点上要发布的服务全部注册到ZooKeeper上
    ZkClient zkclient;
    zkclient.start();

    // serviceName 为永久节点, methodName 为临时节点
    for (auto& sp : m_serviceMap) {
        const std::string& serviceName = sp.first;
        const ServiceInfo& serviceInfo = sp.second;

        // 1. 创建服务根节点
        std::string servicePath = "/" + serviceName;
        char servicePathData[128] = {0};
        sprintf(servicePathData, "%s:%d", ip.c_str(), port);
        zkclient.create(servicePath.c_str(), servicePathData, strlen(servicePathData), 0);  // 0 表示永久节点

        // 2. 为每个方法创建临时节点（如果希望是永久节点，ZOO_EPHEMERAL 可改为 0）
        for (const auto& mp : serviceInfo.method_map) {
            const std::string& methodName = mp.first;
            std::string methodPath = servicePath + "/" + methodName;   // e.g. /UserServiceRpc/Login
            zkclient.create(methodPath.c_str(), servicePathData, strlen(servicePathData), ZOO_EPHEMERAL);
            LOG(INFO) << "Registered method: " << methodPath << " -> " << servicePathData;
        }
    }

    // rpc 服务端准备启动, 打印信息
    printf("RpcProvider start service at [%s:%d]\n", ip.c_str(), port);

    // 启动网络服务
    server->start();
    this->m_eventLoop.loop();   // 进入事件循环
}


// 连接回调函数，处理客户端连接事件
void RpcProvider::onConnection(const muduo::net::TcpConnectionPtr& conn){
    if( !conn->connected() ){
        // 如果连接关闭, 则断开连接
        conn->shutdown();
    }
}


// 消息回调函数，处理客户端发送的RPC请求
void RpcProvider::onMessage(const muduo::net::TcpConnectionPtr& conn, muduo::net::Buffer* buffer, muduo::Timestamp receiveTime){
    printf("onMessage\n");

    // 循环处理缓冲区, 解决粘包问题
    while( buffer->readableBytes() >= 4 ){
        // 1.预读取前 4 个字节(Total length)
        // peek() 不会移动 buffer 的读指针
        uint32_t totalLen = 0;
        std::memcpy(&totalLen, buffer->peek(), 4);
        totalLen = ntohl(totalLen);

        // 2.检查数据是否完整(拆包处理)
        // 如果缓冲区剩余数据小于 4 字节长度头 + 内容长度, 说明包没收全, 退出等下一次
        if( buffer->readableBytes() < 4+totalLen ){
            break;
        }

        // -------- 数据包完整, 开始拆包 --------
        // 3.读取数据
        buffer->retrieve(4);    // 消耗掉前4个字节的长度头

        // 读取 4 字节的 Header Length
        uint32_t headerLen = 0;
        const char* dataPtr = buffer->peek();
        std::memcpy(&headerLen, dataPtr, 4);
        headerLen = ntohl(headerLen);
        buffer->retrieve(4);        // 消耗掉 header Length

        // 读取 Header 数据
        std::string rpcHeaderStr(buffer->peek(), headerLen);
        rpc::RpcHeader rpcHeader;
        buffer->retrieve(headerLen);

        // 读取 Body 数据(args)
        uint32_t argsSize = totalLen - 4 - headerLen;   // 总长度 - header长度字段(4) - header内容
        std::string argsStr(buffer->peek(), argsSize);
        buffer->retrieve(argsSize);     // 消耗掉 body data

        // 4.业务逻辑处理
        if( !rpcHeader.ParseFromString(rpcHeaderStr) ){
            std::cout << "header parse error" << std::endl;
            return ;
        }

        std::string serviceName = rpcHeader.service_name();
        std::string methodName = rpcHeader.method_name();

        auto it = m_serviceMap.find( serviceName );
        if( it == m_serviceMap.end() ){
            printf("%s is not exost!\n", serviceName.c_str());
            return;
        }
        auto mit = it->second.method_map.find(methodName);
        if( mit == it->second.method_map.end() ){
            printf("%s.%s is not exist!\n", serviceName.c_str(), methodName.c_str());
            return ;
        } 

        google::protobuf::Service* service = it->second.service;
        const google::protobuf::MethodDescriptor* method = mit->second;

        google::protobuf::Message* request = service->GetRequestPrototype(method).New();
        if( !request->ParseFromString(argsStr) ){
            printf("request parse error\n");
            return;
        }
        google::protobuf::Message* response = service->GetResponsePrototype(method).New();
        google::protobuf::Closure *done = google::protobuf::NewCallback<RpcProvider,const muduo::net::TcpConnectionPtr &,google::protobuf::Message *>
                                                                        (this, &RpcProvider::sendRpcResponse, conn, response);
        service->CallMethod(method, nullptr, request, response, done);
    }
}


// 发送RPC响应给客户端
void RpcProvider::sendRpcResponse(const muduo::net::TcpConnectionPtr& conn, google::protobuf::Message* response){
    std::string resStr;
    if( response->SerializeToString(&resStr) ){
        // 构造响应: [4 bytes Total len] + [Serialized response data]
        uint32_t len = resStr.size();
        uint32_t netLen = htonl(len);

        std::string sendBuf;
        sendBuf.resize(4+len);

        // 填入长度
        std::memcpy(&sendBuf[0], &netLen, 4);
        // 填入数据
        std::memcpy(&sendBuf[4], resStr.data(), len);
        conn->send(sendBuf);
    }else{
        printf("serialize response error!\n");
    }

}
