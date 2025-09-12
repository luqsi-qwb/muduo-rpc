#pragma once
#include <zookeeper/zookeeper.h>
#include <semaphore.h>
#include <string>


//对zookeeper原生的客户端api进行封装


class ZkClient{
public:
    ZkClient();
    ~ZkClient();

    //zclient启动连接zkserver
    void Start();
    //根据指定结点注册znode节点
    void Create(const char* path,const char* data,int datalen,int state = 0);
    //根据参数指定的znode节点路径或者znode的值
    std::string GetData(const char* path);

private:
    // zk的客户端句柄
    zhandle_t* zhandle_t_;
};

