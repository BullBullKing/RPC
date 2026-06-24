/* ************************************************************************
> File Name:     zookeeperUtil.h
> Author:        BullBullKing
> Created Time:  2026-05-06 15:56:35
> Description:   ZooKeeper client wrapper with node creation, query, and callback synchronization
 ************************************************************************/

#ifndef ZookeeperUtil_H
#define ZookeeperUtil_H


#include <semaphore.h>
#include <zookeeper/zookeeper.h>
#include <string>


// zk客户端
class ZkClient{
public:
    ZkClient(); 
    ~ZkClient();
 
    void start();                               // 建立与 ZooKeeper 服务器的连接
    void create(const char* path, const char* data, int datalen, int state=0);  //在zkserver中创建一个节点，将服务名称和地址写入 ZooKeeper
    std::string getData(const char* path);      // 根据指定的path,从 ZooKeeper 获取服务提供者的地址

private:
    zhandle_t* m_zhandle;       // Zk的客户端句柄

};

#endif