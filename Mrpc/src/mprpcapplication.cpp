#include "mprpcapplication.h"
#include <cstdlib>
#include <iostream>
#include <unistd.h>

RpcConfig MprpcApplication::config_;

MprpcApplication::MprpcApplication() {}

MprpcApplication &MprpcApplication::GetInstance() {
  static MprpcApplication app;
  return app;
}

RpcConfig& MprpcApplication::GetConfig(){
    return config_;
}

//进行初始化
void MprpcApplication::Init(int argc, char **argv) {
  //
  if (argc < 2) {
    std::cout << "格式: command -i <配置文件路径>" << std::endl;
    exit(EXIT_FAILURE);
  }
  int o;
  std::string config_file;
  while (-1 != (o = getopt(argc, argv, "i:"))) {
    switch (o) {
    case 'i': //说明后面有参数
      config_file = optarg;
      break;
    case '?':
      std::cout << "格式: command -i <配置文件路径>" << std::endl;
      exit(EXIT_FAILURE);
    case ':':
      std::cout << "格式: command -i <配置文件路径>" << std::endl;
      exit(EXIT_FAILURE);
    default:
      break;
    }
  }
  //加载文件格式
  config_.LoadConfigFile(config_file.c_str());
}