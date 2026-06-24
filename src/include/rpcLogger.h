/* ************************************************************************
> File Name:     rpcLogger.h
> Author:        BullBullKing
> Created Time:  2026-04-28 15:01:18
> Description:   The header file for RPC Logger, containing the 
                definitions of the RPC Logger class, which is responsible
                 for handling the communication between client and server.
 ************************************************************************/


 #ifndef RPC_LOGGER_H
 #define RPC_LOGGER_H

 
 #include <glog/logging.h>
 #include <string>

class RpcLogger{
public:
    explicit RpcLogger(const char* argv0){
        google::InitGoogleLogging(argv0);
        FLAGS_colorlogtostderr = true;      // 开启日志输出到终端时的彩色显示（INFO绿色/WARNING黄色/ERROR红色）
        FLAGS_logtostderr = true;           // 设置日志默认输出到标准错误流(stderr)，而不是文件
    }

    ~RpcLogger(){
        // 关闭glog日志库，做资源清理
        google::ShutdownGoogleLogging();
    }

    static void info(const std::string &message){
        // 输出INFO级别的日志，glog的标准日志级别
        LOG(INFO) << message;
    }

    static void warning(const std::string &message){
        // 输出WARNING级别的日志
        LOG(WARNING) << message;
    }

    static void error(const std::string &message){
        // 输出ERROR级别的日志
        LOG(ERROR) << message;
    }

    static void fatal(const std::string& message){
        // 输出FATAL级别日志，程序会abort退出
        LOG(FATAL) << message;
    }


private:
    RpcLogger(const RpcLogger&) = delete;
    RpcLogger& operator=(const RpcLogger&) = delete;

};


#endif

