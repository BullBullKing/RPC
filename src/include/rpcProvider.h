/* ************************************************************************
> File Name:     rpcProvider.h
> Author:        BullBullKing
> Created Time:  2026-05-06 15:56:35
> Description:   The header file for RPC Provider, containing the 
                definitions of the RPC provider class, which is responsible
                 for initializing the RPC framework and managing the global configuration.
 ************************************************************************/
 
 
 #ifndef RpcProvider_H
 #define RpcProvider_H

#include "google/protobuf/service.h"     // 包含 protobuf 服务基类，用于定义 RPC 服务接口
#include <google/protobuf/descriptor.h>  // 包含 protobuf 描述符，用于动态获取服务和方法信息
#include <muduo/net/TcpServer.h>         // 包含 muduo 库的 TcpServer 类，用于创建 TCP 服务器
#include <muduo/net/EventLoop.h>         // 包含 muduo 库的事件循环类，用于处理网络事件
#include <muduo/net/InetAddress.h>       // 包含 muduo 库的 IP 地址类，用于绑定地址和端口
#include <muduo/net/TcpConnection.h>     // 包含 muduo 库的 TCP 连接类，表示一个客户端连接
#include "zookeeperUtil.h"               // 包含 ZooKeeper 工具类，用于服务注册与发现
#include <string>
#include <unordered_map>
#include <functional>

 
// 服务信息结构体：存储一个完整的RPC服务（包含服务本身 + 服务下所有方法）
struct ServiceInfo{
    // 指向protobuf生成的服务对象
    google::protobuf::Service* service;  
    // 方法名 --> 方法描述符的映射表: 根据客户端传过来的方法名，快速找到要执行的函数
    std::unordered_map<std::string, const google::protobuf::MethodDescriptor*> method_map; 
};


 
class RpcProvider{
public:
    ~RpcProvider();
    void notifyService(google::protobuf::Service* service);  // 注册protobuf服务对象，将服务对象添加到服务映射表中
    void Run();  // 启动rpc服务，等待客户端连接 

private:
    void onConnection(const muduo::net::TcpConnectionPtr& conn);    // TcpServer 连接回调函数,当有新客户端连接或断开时被调用
    void onMessage(const muduo::net::TcpConnectionPtr& conn, muduo::net::Buffer* buf, muduo::Timestamp time);    // TcpServer 消息回调函数,收到客户端消息时被调用，解析rpc请求并调用方法
    void sendRpcResponse(const muduo::net::TcpConnectionPtr& conn, google::protobuf::Message* response);    // 将rpc响应数据序列化,发送到客户端
    
private:
    muduo::net::EventLoop m_eventLoop;  // 事件循环，用于处理网络事件
    std::unordered_map<std::string, ServiceInfo> m_serviceMap;  // 服务名 --> 服务信息的映射表
}; 


 #endif