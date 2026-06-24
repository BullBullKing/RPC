#include "rpcController.h"

// 构造函数: 创建一个rpc控制器实例, 用于管理一次rpc调用的状态与错误
rpc::RpcController::RpcController(){
    this->m_failed = false;
    this->m_errText = "";
}


// 重置控制器状态, 清除失败标志和错误信息
void rpc::RpcController::Reset(){
    this->m_failed = false;
    this->m_errText = "";
}


// 返回本次rpc调用是否失败
bool rpc::RpcController::Failed() const{
    return this->m_failed;
}


// 返回详细的错误文本描述
std::string rpc::RpcController::ErrorText() const{
    return this->m_errText;
}


// 手动将该控制器标记为失败, 并设置具体的错误原因字符串
void rpc::RpcController::SetFailed(const std::string& reason){
    this->m_failed = true;
    this->m_errText = reason;
}


// ============ 以下三个方法为取消操作相关功能, 目前尚未实现具体的内部逻辑 ============
// 启动rpc取消流程
void rpc::RpcController::StartCancel(){
    // 目前为空，未实现具体功能
}

// 检查本次rpc调用是否已被取消
bool rpc::RpcController::IsCanceled() const{
    return false;  // 默认返回false，表示未被取消
}

// 注册一个回调，当 RPC 被取消时得到通知
void rpc::RpcController::NotifyOnCancel(google::protobuf::Closure* callback){
    // 目前为空，未实现具体功能
}