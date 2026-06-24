/* ************************************************************************
> File Name:     rpcConfig.h
> Author:        BullBullKing
> Created Time:  2026-04-27 19:08:41
> Description:   The header file for RPC Config, containing the definitions of the RPC config class
 ************************************************************************/

 #ifndef RpcConfig_H
 #define RpcConfig_H

#include <string>
#include <unordered_map>

class RpcConfig{
public:
    void loadConfigFile(const char* configFile);   // 加载配置文件，参数为文件路径
    std::string load(const std::string& key);      // 根据key查找对应的value，返回配置值

private:
    void trim(std::string& str);       // 去除字符串首尾的空格、换行符等空白字符

public:
    std::unordered_map<std::string, std::string> configMap;  // 存储配置的哈希表：key->value
    
};


 #endif


