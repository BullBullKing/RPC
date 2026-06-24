/* ************************************************************************
> File Name:     rpcController.h
> Author:        BullBullKing
> Created Time:  2026-04-27 21:53:18
> Description:   The header file for RPC Controller, containing the 
                definitions of the RPC controller class, which is responsible
                 for handling the communication between client and server.
 ************************************************************************/
 

#ifndef RpcController_h
#define RpcController_h

#include <google/protobuf/service.h>
#include <string>

namespace rpc{

    class RpcController: public google::protobuf::RpcController{
    public:
        RpcController();
        // 覆盖 google::protobuf::RpcController 的纯虚方法
        void Reset() override;                                         // 重置控制器状态, 清除失败标志和错误信息
        bool Failed() const override;                                  // 返回本次rpc调用是否失败
        std::string ErrorText() const override;                        // 返回详细的错误文本描述
        void SetFailed(const std::string &reason) override;            // 手动将该控制器标记为失败, 并设置具体失败原因

        // 取消操作相关
        void StartCancel() override;
        bool IsCanceled() const override; 
        void NotifyOnCancel(google::protobuf::Closure* callback) override;
    private:
        bool m_failed;              // 标记 RPC 方法执行过程中是否发生了错误
        std::string m_errText;      // 存储 RPC 方法执行过程中产生的具体错误描述信息
    };

}


#endif


