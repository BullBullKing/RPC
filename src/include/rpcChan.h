/* ************************************************************************
> File Name:     rpcChan.h
> Author:        BullBullKing
> Created Time:  2026-04-27 21:52:40
> Description:   The header file for RPC Channel, containing the 
                definitions of the RPC channel class, which is responsible
                 for handling the communication between client and server.
 ************************************************************************/
// 此类是继承自google::protobuf::RpcChannel
// 目的是为了给客户端进行方法调用的时候，统一接收的

#ifndef RpcChannel_h
#define RpcChannel_h


#include <google/protobuf/service.h>
#include "zookeeperUtil.h"


class RpcChan : public google::protobuf::RpcChannel{
public:
    RpcChan(bool connectNow);
    virtual ~RpcChan();

    void CallMethod(const ::google::protobuf::MethodDescriptor* method,
                    ::google::protobuf::RpcController* controller,
                    const ::google::protobuf::Message* request,
                    ::google::protobuf::Message* response,
                    ::google::protobuf::Closure* done) override ;

private:
    bool newConnect(const char* ip, uint16_t port);
    std::string queryServiceHost(ZkClient* zkclient, std::string serviceName, std::string methodName, int& idx);
    ssize_t recvExact(int fd, char* buf, size_t size);      // 确保读取指定长度的数据，解决TCP拆包

private:
    int m_clientfd;     // 存放客户端套接字
    std::string m_serviceName;
    std::string m_methodName; 
    std::string m_ip;
    uint16_t m_port;
    int m_idx;          // 用来划分服务器ip和port的下标
};

 #endif
