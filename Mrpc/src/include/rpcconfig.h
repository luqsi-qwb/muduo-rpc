#pragma once
#include <string>
#include <unordered_map>
//读取配置文件到map当中

class RpcConfig{
public:
    void LoadConfigFile(const char* config_file);//加载配置文件

    const std::string load(const std::string name);//查找配置

private:
    std::unordered_map<std::string, std::string>configs_;
};