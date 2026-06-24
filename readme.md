# 项目概述

本项目基于protobuf的c++分布式网络通信框架，使用了zookeeper作为服务中间件，负责解决在分布式服务部署中 服务的发布与调用、消息的序列与反序列化、网络包的收发等问题，使其能提供高并发的远程函数调用服务，可以让使用者专注于业务，快速实现微服务的分布式部署。

## 运行环境

Ubuntu 26.04 LTS

## 库准备
1. 安装基础工具
```shell
sudo apt-get install -y wget cmake build-essential unzip
```

2. **Muduo 库 2.0.3**  
Muduo 是一个基于多线程 Epoll 模式的高效网络库，负责数据流的网络通信。


3. **Zookeeper 库 3.9.5**  
Zookeeper 负责服务注册与发现，动态记录服务的 IP 地址及端口号，以便调用端快速找到目标服务。

4. **Protobuf 库 3.21.12**  
Protobuf 负责 RPC 方法的注册、数据的序列化与反序列化。
相较于 XML 和 JSON，Protobuf 是二进制存储，效率更高。


5. **boost库版本 1.90.0**


6. **Glog 日志库版本 0.7.1**  
Glog 是一个高效的异步日志库，用于记录框架运行时的调试与错误日志。

## 编译指令

第一步：进入到Krpc文件
```shell
cd RPC
```

第二步：生成项目可执行程序
```shell
mkdir build && cd build && cmake .. && make -j${nproc} 
```

第三步：然后进入到test文件夹下，找到user.proto文件执行以下命令,会生成user.pb.h和user.pb.cc：
```shell
cd test
protoc --cpp_out=. user.proto
```

第四步：进入到src文件下，找到rpcheader.proto文件同样会生成如上pb.h和pb.cc文件
```shell
cd src
protoc --cpp_out=. rpcheader.proto
```

第五步：进入到bin文件夹下,分别运行./server和./client，即可完成服务发布和调用。

- 进入bin文件:
```shell
cd bin
```
- server:
```shell
./server -i test.conf
```

- client:
```shell
./client -i test.conf
```

**注意**： 需要重新编译只需要在build目录下执行MAKE -J${4} 即可。


## 整体的框架

- muduo网络库：负责RPC服务数据流的底层网络通信，基于多线程epoll IO多路复用模型实现：
    - 服务发布端监听端口，接收客户端（RPC调用端）的TCP连接请求；
    - 收到客户端请求后，触发预先绑定的回调函数，处理远端发起的函数调用逻辑；
    - 内置TCP粘包处理机制：自定义一套客户端与服务端统一的消息传输协议，消息头部记录方法名、数据包长度，完整拆分数据包，解决TCP流式传输的粘包/拆包问题。

- Protobuf 序列化与RPC代码生成
  - **数据序列化/反序列化**：采用二进制格式存储传输数据，对比XML、JSON文本格式，无冗余元数据，编解码速度更快、占用带宽更小；
  - **RPC服务代码生成**：通过`.proto`文件定义`service`服务与接口方法，编译后自动生成配套代码：
    - **服务端**：生成基础RPC服务基类，业务服务类继承该基类，重写对应接口（如`Login`、`Register`），填充本地业务逻辑；
    - **客户端**：生成`XXX_Stub`存根类，业务代码通过Stub对象调用远程接口，发起RPC请求；
  - **调用链路设计**：Stub类不包含任何网络通信逻辑，构造时必须传入自定义`RpcChannel`通道对象，所有远程方法调用最终统一转发至`RpcChannel::CallMethod`接口，由通道完成底层网络发送；
  - 编译部署：将protoc生成的`xxx.pb.h`、`xxx.pb.cc`纳入项目编译，链接Protobuf库即可使用。

- ZooKeeper 分布式服务注册与发现：借助ZooKeeper实现分布式场景下RPC服务的动态管理，配套封装`ZookeeperUtil`工具类统一操作：
    - **服务注册（RPC提供者）**：通过工具类连接指定IP、端口的ZooKeeper集群，在集群内创建**临时节点**，写入自身服务IP与端口信息；进程断开时临时节点自动销毁，自动下线失效服务；
    - **服务发现（RPC调用者）**：客户端连接ZooKeeper后读取对应服务节点，获取所有可用服务提供者地址；同时注册Watcher监听，当服务节点新增/下线、IP端口变更时，实时收到通知，动态更新可用服务列表。

- Glog 日志库：项目集成Glog日志组件，采用异步日志写入方案，统一记录RPC服务运行日志、请求报错、调用链路信息，方便线上问题排查。



## 总结
- RPC是一个基于protobuf的C++分布式网络通信框架，旨在简化微服务的部署与调用。
- 通过结合Muduo库、Zookeeper和Glog，RPC提供了高效的网络通信、服务注册与发现以及日志记录功能。
- 该框架支持高并发的远程函数调用，允许开发者专注于业务逻辑的实现。
- 项目的设计考虑了性能和易用性，适合在现代分布式系统中使用。
- 未来将继续完善，欢迎更多开发者参与学习与贡献。
