# 收集当前目录下所有 .cc 和 .cpp 源文件，存入 SERVER_SRCS 变量
file(GLOB SERVER_SRCS ${CMAKE_CURRENT_SOURCE_DIR}/*.cc ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)

# 收集上一级目录中所有 protobuf 生成的 .pb.cc 文件，存入 PROTO_SRCS 变量
file(GLOB PROTO_SRCS ${CMAKE_CURRENT_SOURCE_DIR}/../*.pb.cc)

# 定义可执行文件 server，由 SERVER_SRCS 和 PROTO_SRCS 中的源文件编译而成
add_executable(server ${SERVER_SRCS} ${PROTO_SRCS})

# 为 server 链接 rpc_core 库以及父目录传递过来的所有外部依赖库（如 protobuf, muduo, glog 等）
target_link_libraries(server rpc_core ${LIBS})

# 为 server 目标单独添加编译选项：使用 C++14 标准，开启大部分警告
target_compile_options(server PRIVATE -std=c++14 -Wall)

# 设置 server 的输出属性：将生成的可执行文件放到项目根目录的 bin 文件夹下
set_target_properties(server PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/bin)