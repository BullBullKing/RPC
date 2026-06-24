# 收集当前源码目录下所有 .cc 和 .cpp 文件
file(GLOB Client_SRCS ${CMAKE_CURRENT_SOURCE_DIR}/*.cc ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)

# 收集上一级目录中所有由 protoc 生成的 .pb.cc 文件
file(GLOB PROTO_SRCS ${CMAKE_CURRENT_SOURCE_DIR}/../*.pb.cc)

# 定义可执行文件 client，由收集到的客户端源文件和 protobuf 源文件共同编译
add_executable(client ${Client_SRCS} ${PROTO_SRCS})

# 为 client 链接项目核心库 rpc_core 以及顶层传递的所有外部依赖库（protobuf, muduo, glog, zookeeper 等）
target_link_libraries(client rpc_core ${LIBS})

# 为 client 目标单独指定编译选项：使用 C++14 标准，并开启大部分警告 (-Wall)
target_compile_options(client PRIVATE -std=c++14 -Wall)

# 设置输出属性：将生成的可执行文件 client 放到项目根目录下的 bin 文件夹中
set_target_properties(client PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/bin)
