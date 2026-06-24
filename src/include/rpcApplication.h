/* ************************************************************************
> File Name:     rpcApplication.h
> Author:        BullBullKing
> Created Time:  2026-04-27 19:08:41
> Description:   The header file for RPC Application, containing the 
                definitions of the RPC application class, which is responsible
                 for initializing the RPC framework and managing the global configuration.
 ************************************************************************/

#ifndef RpcApplication_H
#define RpcApplication_H


#include <mutex>
#include <iostream>
#include <unistd.h>
#include "rpcConfig.h"
#include "rpcChan.h"            // 包含RPC通道头文件，用于客户端与服务端的通信
#include "rpcController.h"      // 包含控制器头文件，用于设置/获取RPC调用的上下文状态


class RpcApplication{
public:
    static void init(int argc, char** argv);     // 初始化框架，传入命令行参数
    static RpcApplication& getInstance();        // 获取单例对象的引用
    static void delInstance();                   // 手动删除单例对象，释放资源
    static RpcConfig& getConfig();               // 获取全局配置对象的引用    

private:
    RpcApplication(){}                               // 构造函数设为私有，防止外部直接实例化
    ~RpcApplication(){}                              // 析构函数设为私有，防止外部直接销毁对象
    RpcApplication(const RpcApplication&) = delete;  // 删除拷贝构造函数，禁止拷贝
    RpcApplication(RpcApplication&&) = delete;       // 删除移动构造函数，禁止移动

private:
    static RpcConfig s_config;              // 全局配置对象，存储框架配置信息
    static RpcApplication* s_application;   // 单例对象指针，指向全局唯一的单例实例
    static std::mutex s_mutex;              // 互斥锁，用于保证单例创建时的线程安全

}; 



#endif



