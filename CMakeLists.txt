cmake_minimum_required(VERSION 3.10)

project(Rpc)                # 定义项目名称为 Rpc

set(CMAKE_CXX_STANDARD 14)  # 设置全局 C++ 标准为 C++14

set(CMAKE_CXX_STANDARD_REQUIRED ON)     # 强制要求使用 C++14 标准（编译器若不支持则报错）

add_compile_definitions(GLOG_USE_GLOG_EXPORT)   # 解决 glog >= 0.7.0 的兼容性问题：定义 GLOG_USE_GLOG_EXPORT 宏
add_compile_definitions(GOOGLE_GLOG_DLL_DECL=)  # 这行在老版本 glog 需要，保留无害（定义空的 GOOGLE_GLOG_DLL_DECL 宏）



# ---------- 查找 Protobuf ----------
find_package(Protobuf CONFIG QUIET)         # 尝试使用 CONFIG 模式查找 Protobuf（静默模式，找不到也不会报错）
if(NOT Protobuf_FOUND)      # 如果 CMake 没有通过 CONFIG 模式找到 Protobuf
    find_path(PROTOBUF_INCLUDE_DIR google/protobuf/message.h PATHS /usr/local/include)      # 手动查找 Protobuf 头文件路径（在 /usr/local/include 下找 google/protobuf/message.h）
    find_library(PROTOBUF_LIBRARY protobuf PATHS /usr/local/lib)    # 手动查找 Protobuf 库文件（在 /usr/local/lib 下找 libprotobuf）
    
    if(PROTOBUF_INCLUDE_DIR AND PROTOBUF_LIBRARY)           # 如果头文件和库文件都找到了
        set(Protobuf_FOUND TRUE)                            # 标记 Protobuf 已找到  
        set(Protobuf_INCLUDE_DIRS ${PROTOBUF_INCLUDE_DIR})  # 设置 Protobuf 头文件目录变量
        set(Protobuf_LIBRARIES ${PROTOBUF_LIBRARY})         # 设置 Protobuf 库文件变量
    else()
        message(FATAL_ERROR "Protobuf not found.")          # 如果找不到，输出致命错误并停止配置
    endif()
else()
    if(NOT Protobuf_INCLUDE_DIRS)       # CONFIG 模式找到了 Protobuf，但可能某些变量未自动填充
        get_target_property(Protobuf_INCLUDE_DIRS protobuf::libprotobuf INTERFACE_INCLUDE_DIRECTORIES)  # 从导入目标中提取头文件目录
    endif()
    if(NOT Protobuf_LIBRARIES)
        set(Protobuf_LIBRARIES protobuf::libprotobuf)        # 将导入目标赋值给库变量（CMake 会自动处理链接依赖）
    endif()
endif()

# 添加 Protobuf 头文件目录到全局包含路径
include_directories(${Protobuf_INCLUDE_DIRS})
message(STATUS "Found Protobuf: ${Protobuf_LIBRARIES}")     # 输出一条信息，显示使用的 Protobuf 库



# ---------- 查找 glog ----------
find_path(GLOG_INCLUDE_DIR glog/logging.h PATHS /usr/local/include /usr/include)    # 手动查找 glog 头文件（glog/logging.h）所在目录
find_library(GLOG_LIBRARY glog PATHS /usr/local/lib /usr/lib/x86_64-linux-gnu)      # 手动查找 glog 库文件（libglog）

if(GLOG_INCLUDE_DIR AND GLOG_LIBRARY)               # 如果头文件和库都找到
    include_directories(${GLOG_INCLUDE_DIR})        # 添加 glog 头文件路径
    message(STATUS "Found glog: ${GLOG_LIBRARY}")   # 输出找到的 glog 库路径
else()
    message(FATAL_ERROR "glog not found")           # 如果找不到，输出致命错误并停止配置
endif()



# ---------- 查找 zookeeper_mt 库 ----------
find_library(ZK_LIB zookeeper_mt PATHS /usr/lib/x86_64-linux-gnu /usr/local/lib)    # 查找 libzookeeper_mt 库文件
if(ZK_LIB)          # 如果找到
    message(STATUS "Found zookeeper: ${ZK_LIB}")        # 输出信息
else()
    message(FATAL_ERROR "zookeeper_mt not found.")      # 找不到则报致命错误
endif()




# ---------- 通用包含目录 ----------
include_directories(/usr/local/include)     # 添加 /usr/local/include 以便找到 muduo、boost 等手动安装的库头文件
link_directories(/usr/local/lib)            # 告诉链接器去 /usr/local/lib 找 muduo 等库

# ---------- 其他库 ----------
# 集中定义所有需要链接的公共库
set(LIBS
    ${Protobuf_LIBRARIES}   # Protobuf 库
    pthread                 # POSIX 线程库
    ${ZK_LIB}               # ZooKeeper 多线程客户端库
    ${GLOG_LIBRARY}
    muduo_net               # muduo 网络库
    muduo_base              # muduo 基础库
)


# ---------- 子目录 ----------
add_subdirectory(src)       # 添加 src 子目录
add_subdirectory(test)      # 添加 test 子目录（测试代码）