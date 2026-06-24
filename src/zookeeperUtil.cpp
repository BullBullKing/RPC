#include "zookeeperUtil.h"
#include "rpcApplication.h"
#include "rpcLogger.h"

#include <zookeeper/zookeeper.h>
#include <condition_variable>
#include <mutex>
#include <string>

std::mutex g_condMutex;           // 全局锁
std::condition_variable g_cond;   // 条件变量
bool g_isConnected = false;       // 标记Zookeeper客户端是否成功连接



// 全局的watcher观察器，用于接收ZooKeeper服务器的通知
void global_watcher(zhandle_t *zh, int type, int status, const char *path, void *watcherCtx){
    if (type == ZOO_SESSION_EVENT) {  // 回调消息类型和会话相关的事件
        if (status == ZOO_CONNECTED_STATE) {  // ZooKeeper客户端和服务器连接成功
            std::lock_guard<std::mutex> lock(g_condMutex);  // 加锁保护
            g_isConnected = true;  // 标记连接成功
        }
    }
    g_cond.notify_all();  // 通知所有等待的线程
}


// 构造函数，初始化ZooKeeper客户端句柄为空
ZkClient::ZkClient() : m_zhandle(nullptr) {}


// 析构函数，关闭ZooKeeper连接
ZkClient::~ZkClient(){
    if( this->m_zhandle != nullptr ){
        zookeeper_close( this->m_zhandle );
    }
    this->m_zhandle = nullptr;
}


// 本机启动ZooKeeper客户端，连接ZooKeeper服务器
void ZkClient::start(){
    std::string host = RpcApplication::getInstance().getConfig().load("zookeeperip"); 
    std::string port = RpcApplication::getInstance().getConfig().load("zookeeperport");
    std::string connstr = host + ":" + port;        // ip:port
    std::cout << "connstr" << connstr << std::endl;

    /*
    zookeeper_mt：多线程版本
    ZooKeeper的API客户端程序提供了三个线程：
        1. API调用线程
        2. 网络I/O线程（使用pthread_create和poll）
        3. watcher回调线程（使用pthread_create）
    */  

    // 使用 zookeeper_init初始化一个 Zookeeper 客户端对象, 异步建立与服务器的连接
    m_zhandle = zookeeper_init(connstr.c_str(), global_watcher, 6000, nullptr, nullptr, 0);
    if( m_zhandle==nullptr ){   // 初始化失败
        LOG(ERROR) << "zookeeper_init error";
        exit(EXIT_FAILURE);
    }

    // 等待连接成功
    std::unique_lock<std::mutex> lock(g_condMutex);
    g_cond.wait(lock, []{
        return g_isConnected;
    });
    LOG(INFO) << "zookeeper_init success";

}


// 创建 Zookeeper 节点
void ZkClient::create(const char* path, const char* data, int datalen, int state){

    // 使用异步接口并通过条件变量等待回调完成，模拟同步行为
    struct AsyncStatResult {
        std::mutex m;
        std::condition_variable cv;
        int rc = -1;
        bool done = false;
    };

    stat_completion_t stat_completion = [](int rc, const struct Stat* /*stat*/, const void* data){
        AsyncStatResult* r = (AsyncStatResult*)data;
        {
            std::lock_guard<std::mutex> lk(r->m);
            r->rc = rc;
            r->done = true;
        }
        r->cv.notify_one();
    };

    AsyncStatResult* statRes = new AsyncStatResult();
    int rc = zoo_aexists(m_zhandle, path, 0, stat_completion, statRes);
    if( rc != ZOK ){
        delete statRes;
        LOG(ERROR) << "zoo_aexists error: " << rc;
        return;
    }
    {
        std::unique_lock<std::mutex> lk(statRes->m);
        statRes->cv.wait(lk, [statRes]{ return statRes->done; });
    }
    int exist = statRes->rc;
    delete statRes;

    if( exist==ZNONODE ){   // 如果节点不存在
        struct AsyncStringResult {
            std::mutex m;
            std::condition_variable cv;
            int rc = -1;
            bool done = false;
            std::string name;
        };

        string_completion_t string_completion = [](int rc, const char* name, const void* data){
            AsyncStringResult* r = (AsyncStringResult*)data;
            {
                std::lock_guard<std::mutex> lk(r->m);
                r->rc = rc;
                if(name) r->name = name;
                r->done = true;
            }
            r->cv.notify_one();
        };

        AsyncStringResult* createRes = new AsyncStringResult();
        int rc2 = zoo_acreate(m_zhandle, path, data, datalen, &ZOO_OPEN_ACL_UNSAFE, state, string_completion, createRes);
        if( rc2 != ZOK ){
            delete createRes;
            LOG(ERROR) << "zoo_acreate error: " << rc2;
            exit(EXIT_FAILURE);
        }
        {
            std::unique_lock<std::mutex> lk(createRes->m);
            createRes->cv.wait(lk, [createRes]{ return createRes->done; });
        }
        if( createRes->rc == ZOK ){
            LOG(INFO) << "znode create success... path: " << path;
        } else {
            LOG(ERROR) << "znode create failed... path:" << path << " rc:" << createRes->rc;
            delete createRes;
            exit(EXIT_FAILURE);
        }
        delete createRes;
    }

}


// 获取 Zookeeper 节点的数据
std::string ZkClient::getData(const char* path){
    // 定义异步操作结果的结构体：存储zoo_aget异步调用的所有状态和数据
    struct AsyncDataResult {
        std::mutex m;                    // 互斥锁：保护多线程访问共享数据（线程安全）
        std::condition_variable cv;       // 条件变量：等待异步操作完成
        int rc = -1;                      // 存储zookeeper操作返回码（ZOK=成功，其他=失败）
        bool done = false;                // 标记异步操作是否完成（true=完成）
        std::string data;                 // 存储从zookeeper节点获取到的业务数据
    };

    // 定义zoo_aget的回调函数：zookeeper异步操作完成后，自动调用这个函数
    // data_completion_t：zookeeper固定的异步获取数据回调函数类型
    data_completion_t data_completion = [](int rc,                    // zookeeper操作返回码
                                        const char* value,         // 服务端返回的节点数据指针
                                        int value_len,             // 节点数据的长度
                                        const struct Stat* /*stat*/, // 节点状态信息（此处不用，注释掉）
                                        const void* data){        // 自定义上下文（传入的AsyncDataResult对象）
        // 将void*类型的上下文，强转为我们定义的AsyncDataResult结构体指针
        AsyncDataResult* r = (AsyncDataResult*)data;
        {
            // 加锁：保证多线程下修改共享变量的线程安全
            std::lock_guard<std::mutex> lk(r->m);
            r->rc = rc;  // 保存zookeeper返回的操作结果码
            // 如果数据有效（指针非空+长度大于0），将数据赋值到结构体的string中
            if(value && value_len>0) r->data.assign(value, value + value_len);
            r->done = true;  // 标记异步操作已完成
        }
        // 通知等待的主线程：异步操作执行完毕，可以继续执行
        r->cv.notify_one();
    };

    // ====================== 主线程逻辑 ======================
    // 动态创建异步结果对象：用于传递给回调函数，存储异步调用结果
    AsyncDataResult* dataRes = new AsyncDataResult();
    // 调用zookeeper异步API：zoo_aget（异步获取节点数据）
    // 参数：句柄、节点路径、不设置监听、回调函数、自定义上下文
    int arc = zoo_aget(m_zhandle, path, 0, data_completion, dataRes);
    // 检查：异步请求**发起**是否失败（不是执行失败，是发送请求失败）
    if( arc != ZOK ){
        delete dataRes;  // 释放内存，避免内存泄漏
        LOG(ERROR) << "zoo_aget error: " << arc;  // 打印错误日志
        return "";       // 返回空字符串
    }
    {
        // 加锁：配合条件变量等待异步操作完成
        std::unique_lock<std::mutex> lk(dataRes->m);
        // 阻塞等待：直到异步操作完成（done=true）才继续执行
        dataRes->cv.wait(lk, [dataRes]{ return dataRes->done; });
    }
    // 检查：异步操作**执行结果**是否失败（节点不存在/无权限等）
    if( dataRes->rc != ZOK ){
        LOG(ERROR) << "zoo_aget callback rc: " << dataRes->rc;  // 打印回调错误码
        std::string ret = "";  // 定义空返回值
        delete dataRes;        // 释放动态分配的内存
        return ret;            // 返回空字符串
    }
    // 异步操作成功：从结构体中取出获取到的节点数据
    std::string ret = dataRes->data;
    delete dataRes;  // 释放内存，避免内存泄漏
    return ret;      // 返回zookeeper节点中的数据（服务地址+端口）
}


