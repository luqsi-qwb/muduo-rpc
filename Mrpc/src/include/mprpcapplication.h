#pragma once
#include "rpcconfig.h"
#include "rpcchannel.h"
#include "MpRpcController.h"
#include "rpcprovider.h"

//进行rpc框架的初始化操作
//读取配置文件等等


class MprpcApplication {
public:
    static void Init(int argc, char **argv);
    static MprpcApplication &GetInstance();
    static RpcConfig& GetConfig();

    ~MprpcApplication() = default;

private:
    MprpcApplication();
    
    MprpcApplication(const MprpcApplication &) = delete;
    MprpcApplication &operator=(const MprpcApplication &) = delete;

    static RpcConfig config_;
};