#include "rpcprovider.h"
#include "mprpcapplication.h"
#include "rpcheader.pb.h"
#include "zookeeperutil.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <google/protobuf/descriptor.h>
#include <google/protobuf/message.h>
#include <memory>
#include <muduo/net/InetAddress.h>
#include <muduo/net/TcpServer.h>
#include <zookeeper/zookeeper.h>

void RpcProvider::NotifyService(google::protobuf::Service *service) {
  ServiceInfo service_info;
  service_info.service = service;

  //采取多态的形式来获取某个服务的抽象描述
  const google::protobuf::ServiceDescriptor *psd = service->GetDescriptor();

  //获取一下这个服务的名称
  const std::string service_name = psd->name();
  std::cout << "服务名称为: " << service_name << std::endl;

  //获取一下这个服务里面方法的数量
  int method_num = psd->method_count();

  for (int i = 0; i < method_num; i++) {
    const google::protobuf::MethodDescriptor *methed = psd->method(i);
    std::string methed_name = methed->name();
    service_info.method_map[methed_name] = methed;

    std::cout << "方法名为: " << methed_name << std::endl;
  }

  service_map.emplace(service_name, service_info);
}

void RpcProvider::run() {
  //获取一下配置信息
  std::string ip =
      MprpcApplication::GetInstance().GetConfig().load("rpc_server_ip");
  uint16_t port = atoi(MprpcApplication::GetInstance()
                           .GetConfig()
                           .load("rpc_server_port")
                           .c_str());
  muduo::net::InetAddress address(ip, port);
  std::cout << "目标地址: " << ip << ":" << port << std::endl;

  std::shared_ptr<muduo::net::TcpServer> server =
      std::make_shared<muduo::net::TcpServer>(&eventLoop_, address,
                                              "rpcprovider");

  //设置连接回调
  server->setConnectionCallback(
      std::bind(&RpcProvider::connectioncallback, this, std::placeholders::_1));
  //设置消息回调
  server->setMessageCallback(
      std::bind(&RpcProvider::messagecallback, this, std::placeholders::_1,
                std::placeholders::_2, std::placeholders::_3));

  server->setThreadNum(4);

  //将当前rpc节点上要发布的服务全部注册到zk上面，让rpc client可以从zk上发现服务
  ZkClient zkCli;
  zkCli.Start();
  // Service_name为永久性结点，method_name为临时性结点
  for (auto &sp : service_map) {
    // service_name
    std::string service_path = "/" + sp.first;
    zkCli.Create(service_path.c_str(), nullptr, 0);

    for (auto &mp : sp.second.method_map) {

      std::string method_path = service_path + "/" + mp.first;
      char method_path_data[128] = {0};
      sprintf(method_path_data, "%s:%d", ip.c_str(), port);

      //ZOO_EPHEMERAL表示注册一个临时性结点
      zkCli.Create(method_path.c_str(), method_path_data,
                   strlen(method_path_data), ZOO_EPHEMERAL);
    }
  }

  server->start();

  eventLoop_.loop();
}

void RpcProvider::connectioncallback(const muduo::net::TcpConnectionPtr &conn) {
  if (!conn->connected()) {
    //和rpc client的连接关闭了
    conn->shutdown();
  }
}

/*
已建立用户连接的消息回调，当消息来临的时候就说明rpc调用方调用了相应的rpc方法
客户端发送字节数据->服务端需要解析二进制数据，靠的是protobuf来进行相应的编码和解码
服务端需要知道三个数据 服务名称 方法名称  方法参数的长度 方法参数
前面两个就需要在自定义proto文件来进行编码，规定一下头文件的长度为4个字节
*/
void RpcProvider::messagecallback(const muduo::net::TcpConnectionPtr &conn,
                                  muduo::net::Buffer *buffer,
                                  muduo::Timestamp timestamp) {
  //读取一下缓冲区的全部内容
  std::string msg = buffer->retrieveAllAsString();
  //获取一下头文件的size，双方规定了是四个字节
  uint32_t header_size = 0;
  msg.copy((char *)&header_size, 4, 0);

  //获取一下头部
  std::string rpc_header = msg.substr(4, header_size);

  rpcheader::RpcHeader rpcheader;

  std::string service_name;
  std::string method_name;
  uint32_t arg_size;

  if (rpcheader.ParseFromString(rpc_header)) { //如果解析成功
    service_name = rpcheader.service_name();
    method_name = rpcheader.method_name();
    arg_size = rpcheader.arg_size();
  } else { //如果解析失败
    std::cout << "解析头部失败" << std::endl;
    return;
  }
  //获取一下参数
  std::string args = msg.substr(4 + header_size, arg_size);

  //打印调试信息
  std::cout << "======================================" << std::endl;
  std::cout << "header_size: " << header_size << std::endl;
  std::cout << "rpc_header_str" << rpc_header << std::endl;
  std::cout << "service_name: " << service_name << std::endl;
  std::cout << "method_name: " << method_name << std::endl;
  std::cout << "args_str: " << args << std::endl;
  std::cout << "======================================" << std::endl;

  //看一下是否有该服务和该方法
  auto it = service_map.find(service_name);
  if (it == service_map.end()) {
    std::cout << "找不到该服务" << std::endl;
    return;
  }
  auto mit = it->second.method_map.find(method_name);
  if (mit == it->second.method_map.end()) {
    std::cout << "该服务没有这个方法" << std::endl;
    return;
  }

  //获取一下这个服务
  google::protobuf::Service *service = it->second.service;
  //获取一下这个方法
  const google::protobuf::MethodDescriptor *method = mit->second;

  //生成request请求
  google::protobuf::Message *request =
      service->GetRequestPrototype(method).New();

  if (!request->ParseFromString(args)) {
    std::cout << "解析参数失败" << std::endl;
    return;
  }

  //生成respose回复
  google::protobuf::Message *response =
      service->GetResponsePrototype(method).New();

  //给下面的method方法的调用，绑定一个Closure的回调函数，因为模板的实参推演失败，所以需要指定类型
  google::protobuf::Closure *done =
      google::protobuf::NewCallback<RpcProvider,
                                    const muduo::net::TcpConnectionPtr &,
                                    google::protobuf::Message *>(
          this, &RpcProvider::SendRpcResponse, conn, response);
  //在框架上根据远端rpc请求，调用当前rpc节点上发布的方法

  //相当于UserService调用了Login方法
  service->CallMethod(method, nullptr, request, response, done);
}

void RpcProvider::SendRpcResponse(const muduo::net::TcpConnectionPtr &conn,
                                  google::protobuf::Message *response) {
  //将数据反序列发送出去
  std::string msg;
  if (response->SerializeToString(&msg)) {
    conn->send(msg);
  } else {
    std::cout << "数据发送前序列化失败" << std::endl;
    return;
  }
  // rpc通信就像http一样，通信完一次就关闭
  conn->shutdown();
}
