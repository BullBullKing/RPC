#获取当前目录下的所有源文件
file(GLOB SRC_FILES ${CMAKE_CURRENT_SOURCE_DIR}/*.cc ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)

# 获取 protobuf 的生成文件
file(GLOB PROTO_SRCS ${CMAKE_CURRENT_SOURCE_DIR}/*.pb.cc)

#创建静态库或共享库
add_library(rpc_core STATIC ${SRC_FILES} ${PROTO_SRCS}
    include/rpcProvider.h
    rpcProvider.cpp
    include/zookeeperUtil.h
    zookeeperUtil.cpp
    rpcChan.cpp)

# 设置头文件的路径（包含本目录和 Protobuf 的 include）
target_include_directories(rpc_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include ${Protobuf_INCLUDE_DIRS})

# 链接 protobuf 库（使用从顶层 CMake 设置的变量）
target_link_libraries(rpc_core PUBLIC ${Protobuf_LIBRARIES})

# 添加编译选项
target_compile_options(rpc_core PRIVATE -Wall)