#include "zookeeperutil.h"
#include "mprpcapplication.h"
#include <cstdlib>
#include <iostream>
#include <semaphore.h>
#include <string>
#include <zookeeper/zookeeper.h>

//连接成功的回调函数
void global_watcher(zhandle_t *zh, int type, int state, const char *path,
                    void *watcherCtx) {
  if (type == ZOO_SESSION_EVENT) {
    if (state == ZOO_CONNECTED_STATE) {
      sem_t *sem = (sem_t *)zoo_get_context(zh);
      sem_post(sem);
    }
  }
}

ZkClient::ZkClient() : zhandle_t_(nullptr) {}

ZkClient::~ZkClient() {
  if (zhandle_t_ != nullptr) {
    zookeeper_close(zhandle_t_);
  }
}

void ZkClient::Start() {
  //获取一下zk server的ip和端口号
  std::string ip =
      MprpcApplication::GetInstance().GetConfig().load("zookeeper_ip");
  std::string port =
      MprpcApplication::GetInstance().GetConfig().load("zookeeper_port");

  std::string host = ip + ":" + port;

  zhandle_t_ =
      zookeeper_init(host.c_str(), global_watcher, 4000, nullptr, nullptr, 0);
  if (zhandle_t_ == nullptr) {
    std::cout << "zookeeper_init 初始化失败" << std::endl;
    exit(EXIT_FAILURE);
  }

  sem_t sem;
  sem_init(&sem, 0, 0);

  zoo_set_context(zhandle_t_, &sem);

  //等待zhandle_t连接成功，init只是创建了一个句柄，zookeeper会创建三个线程
  // api调用线程 网络ip线程 回调函数线程
  sem_wait(&sem);

  std::cout << "zookeeper 初始化成功" << std::endl;
}

void ZkClient::Create(const char *path, const char *data, int datalen,
                      int state) {
  char path_buff[128];
  int bufferLen = sizeof(path_buff);
  int flag;
  flag = zoo_exists(zhandle_t_, path, 0, nullptr);

  //state控制结点是否为永久性结点
  if (flag ==ZNONODE){
    flag = zoo_create(zhandle_t_, path, data, datalen,
         &ZOO_OPEN_ACL_UNSAFE, state, path_buff, bufferLen);
    if(flag == ZOK){
        //创建结点成功
        std::cout<<"创建结点成功,path is "<<path<<std::endl;
    }
    else {
        std::cout<<"flag Is "<<flag<<std::endl;
        std::cout<<"结点创建失败,path is "<<path<<std::endl;
        exit(EXIT_FAILURE);
    }
  }

  
}

std::string ZkClient::GetData(const char *path) {
    char buf[64];
    int bufferLen = sizeof(buffer);
    int flag = zoo_get(zhandle_t_, path, 0, buf, &bufferLen, nullptr);
    if(flag != ZOK)
    {
        std::cout << "znode get error... flag: " << flag << std::endl;
        return "";
    }
    else
    {
        return buf;
    }
}
