#include "rpcConfig.h"
#include <memory>
#include <iostream>

// 加载配置文件，解析配置文件中的键值对
void RpcConfig::loadConfigFile(const char* configFile){
    // 使用智能指针管理文件指针，确保文件在退出时自动关闭
    std::unique_ptr<FILE, int(*)(FILE*)> pf(fopen(configFile, "r"), fclose);

    if(pf == nullptr){
        exit(EXIT_FAILURE);
    }

    char buf[1024];
    while( fgets(buf, 1024, pf.get()) != nullptr ){
        std::string readBuf(buf);
        this->trim(readBuf);

        // 忽略注释行和空行
        if( readBuf.empty() || readBuf[0] == '#' )
            continue;
        // 查找键值对的分隔符'='
        int index = readBuf.find('=');
        if( index == -1 )
            continue;
        // 提取键值对的key
        std::string key = readBuf.substr(0, index);
        this->trim(key);
        // 提取键值对的value 
        int endIndex = readBuf.find('\n', index);
        std::string value = readBuf.substr(index+1, endIndex-index-1);
        this->trim(value);

        this->configMap.insert( {key, value} );
    }
}


// 根据key查找对应的value
std::string RpcConfig::load(const std::string& key){
    std::unordered_map<std::string, std::string>::iterator it = configMap.find(key);
    if(it == configMap.end()){
        return "";
    }
    return it->second;
}


// 去掉字符串前后的空格
// 去掉字符串 首尾 的 空格、\r、\n（任意组合/任意数量）
void RpcConfig::trim(std::string& str) {
    if (str.empty()) {  // 空字符串直接返回，避免无效操作
        return;
    }

    // 1. 去除 开头 的 [空格, \r, \n]
    std::string::size_type start = str.find_first_not_of(" \r\n");
    if (start != std::string::npos) {
        str = str.substr(start);
    } else {
        // 字符串全是空白字符，直接清空
        str.clear();
        return;
    }

    // 2. 去除 结尾 的 [空格, \r, \n]
    std::string::size_type end = str.find_last_not_of(" \r\n");
    if (end != std::string::npos) {
        str = str.substr(0, end + 1);
    }
}