#include <iostream>
#include <atomic>
#include <thread>
#include <chrono>
#include "rpcApplication.h"
#include "rpcController.h"
#include "rpcLogger.h"
#include "../user.pb.h"



// 发送 rpc 请求的函数, 模拟客户端调用远程服务
void sendRequest(int threadId, std::atomic<int>& successCnt, std::atomic<int>& failCnt, int requestPerThread ){
    // 创建一个 UserServiceRpc_Stub 对象, 用于调用远程的 Rpc 方法
    user::UserServiceRpc_Stub stub(new RpcChan(false));

    // 设置 Rpc 方法的请求参数
    user::LoginRequest request;
    request.set_name("BullBullKing");
    request.set_pwd("123987");

    // 定义 Rpc 方法的响应参数
    user::LoginResponse response;
    rpc::RpcController controller; 
    for(int i = 0; i<requestPerThread; ++i){
        // 调用远程的 Login 方法
        stub.Login(&controller, &request, &response, nullptr);

        // 检查 Rpc 调用是否成功
        if( controller.Failed() ){
            std::cout << controller.ErrorText() << std::endl;  // 打印错误信息
            failCnt++;  // 失败计数加 1
        }else{
            if( int{} == response.result().errcode() ){
                std::cout << "rpc login response success:" << response.success() << std::endl;  // 打印成功信息
                successCnt++;  // 成功计数加 1
            }else{
                std::cout << "rpc login response error : " << response.result().errmsg() << std::endl;  // 打印错误信息
                failCnt++;  // 失败计数加 1
            }
        }
    } // end of for
}



int main(int argc, char** argv){
    const int threadNum = 100;              // 100 个线程
    const int requestPerThread = 5000;      // 每个线程发 5000 次请求

    // 初始化 RPC 框架，解析命令行参数并加载配置文件
    RpcApplication::init(argc, argv);

    // 创建日志对象
    RpcLogger logger("MyRpc");

    std::vector<std::thread> threads;
    std::atomic<int> successCnt(0);         // 成功请求的计数器
    std::atomic<int> failCnt(0);            // 失败请求的计数器

    auto startTime = std::chrono::high_resolution_clock::now();     // 记录测试开始时间

    for(int i=0; i<threadNum; i++){
        threads.emplace_back([argc, argv, i, &successCnt, &failCnt, requestPerThread](){
            sendRequest(i, successCnt, failCnt, requestPerThread);
        });
    }

    for( auto& t : threads ){
        t.join();
    }

    auto endTime = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = endTime - startTime;

    // 输出统计结果
    LOG(INFO) << "Total requests: " << threadNum * requestPerThread;  // 总请求数
    LOG(INFO) << "Success count: " << successCnt;  // 成功请求数
    LOG(INFO) << "Fail count: " << failCnt;  // 失败请求数
    LOG(INFO) << "Elapsed time: " << elapsed.count() << " seconds";  // 测试耗时
    LOG(INFO) << "QPS: " << (threadNum * requestPerThread) / elapsed.count();  // 计算 QPS（每秒请求数）

    return 0;
}