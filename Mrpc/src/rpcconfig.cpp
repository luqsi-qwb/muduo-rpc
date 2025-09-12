#include "rpcconfig.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>


void RpcConfig::LoadConfigFile(const char *config_file){
    //创建一个ifstream流对象
    std::ifstream file(config_file);

    if(!file.is_open()){
        std::cerr<<"配置文件打开失败"<<std::endl;
        exit(-1);
    }

    std::string line;

    while(std::getline(file,line)){
        //去除首尾行空白字符
        line.erase(0,line.find_first_not_of(" "));
        line.erase(line.find_last_not_of(" ")+1);
        
        //跳过空白和解释行
        if(line.empty()||line[0] == '#'){
            continue;
        }

        //输出一下有效配置
        std::cout<<"有效配置："<<line<<std::endl;

        int idx = line.find("=");
        configs_[line.substr(0,idx)]=line.substr(idx+1);
    }    
}

const std::string RpcConfig::load(const std::string name){
    if(configs_.find(name) == configs_.end()){//说明查找失败
        std::cout<<"查找不到这个配置"<<std::endl;
        return "";
    }
    return configs_[name];
}