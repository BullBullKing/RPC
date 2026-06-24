#include "rpcApplication.h"

RpcConfig RpcApplication::s_config;
RpcApplication* RpcApplication::s_application = nullptr;
std::mutex RpcApplication::s_mutex;


// 初始化函数，用于解析命令行参数并加载配置文件
void RpcApplication::init(int argc, char** argv){
    if( argc<2 ){
        std::cout << "格式: command -i [配置文件路径]" << std::endl;
        exit(EXIT_FAILURE);
    }

    int o;
    std::string configFile;
    while( -1 != (o=getopt(argc, argv, "i:")) ){
        switch(o){
            case 'i':       // 如果参数是-i, 将配置文件路径保存到config_file
                configFile = optarg;
                break;
            case '?':       // 如果出现未知参数（不是-i），提示正确格式并退出
                std::cout << "格式: command -i <配置文件路径>" << std::endl;
                exit(EXIT_FAILURE);
                break; 
            case ':':       // 如果-i后面没有跟参数，提示正确格式并退出
                std::cout << "格式: command -i <配置文件路径>" << std::endl;
                exit(EXIT_FAILURE);
                break;
            default:
                break;
        }
    }

    RpcApplication::s_config.loadConfigFile(configFile.c_str());
}


// 获取单例对象的引用，保证全局只有一个实例
RpcApplication& RpcApplication::getInstance(){
    std::lock_guard<std::mutex> lock( RpcApplication::s_mutex );    // 加锁
    if( RpcApplication::s_application == nullptr ){
        RpcApplication::s_application = new RpcApplication();
        atexit( RpcApplication::delInstance );
    }
    return *RpcApplication::s_application;
}


// 手动删除单例对象
void  RpcApplication::delInstance(){
    if( RpcApplication::s_application != nullptr ){
        delete RpcApplication::s_application;
        RpcApplication::s_application = nullptr;
    }
}


// 获取全局配置对象的引用
RpcConfig& RpcApplication::getConfig(){
    return RpcApplication::s_config;
}