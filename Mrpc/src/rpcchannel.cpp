#include "rpcchannel.h"
#include "mprpcapplication.h"
#include "zookeeperutil.h"
#include "rpcheader.pb.h"
#include <cerrno>
#include <cstdio>
#include <google/protobuf/descriptor.h>
#include <netinet/in.h>
#include <string>
#include <sys/socket.h>
#include <sys/types.h>
#include<arpa/inet.h>
#include <unistd.h>



// 4字节头部长度 服务名称 方法名称 参数长度 参数名称
void MpRpcChannel::CallMethod(const google::protobuf::MethodDescriptor *method,
                              google::protobuf::RpcController *controller,
                              const google::protobuf::Message *request,
                              google::protobuf::Message *response,
                              google::protobuf::Closure *done) {
  rpcheader::RpcHeader rpc_header;
  //获取一下服务名称
  const google::protobuf::ServiceDescriptor *service = method->service();
  std::string service_name = service->name();
  std::string method_name = method->name();

  //反序列化一下参数
  std::string args_str;
  if (!request->SerializeToString(&args_str)) {
    controller->SetFailed("参数反序列化失败");
    return;
  }

  uint32_t args_size = args_str.size();

  rpc_header.set_method_name(method_name);
  rpc_header.set_service_name(service_name);
  rpc_header.set_arg_size(args_size);

  //序列化一下头部
  std::string rpc_header_str;
  if(!rpc_header.SerializeToString(&rpc_header_str)){
    controller->SetFailed("序列化头部失败");
    return;
  }
  uint32_t header_size = rpc_header_str.size();

  //组织待发送的rpc请求字符串
  std::string send_rpc_str;
  send_rpc_str.append((char*)&header_size,4);
  send_rpc_str+=rpc_header_str;
  send_rpc_str+=args_str;

  //打印调试信息
  std::cout << "======================================" << std::endl;
  std::cout << "header_size: " << header_size << std::endl;
  std::cout << "rpc_header_str" << rpc_header_str << std::endl;
  std::cout << "service_name: " << service_name << std::endl;
  std::cout << "method_name: " << method_name << std::endl;
  std::cout << "args_str: " << args_str << std::endl;
  std::cout << "======================================" << std::endl;

  //开始简单的tcp编程
  int socketfd = socket(AF_INET, SOCK_STREAM, 0);
  if(socketfd == -1){
    char buf[500];
    snprintf(buf, 500, "创建socket失败,errno is %d",errno);
    controller->SetFailed(buf);
    return;
  }

  // //获取一下端口号和ip号
  // std::string ip = MprpcApplication::GetInstance().GetConfig().load("rpc_server_ip");
  // std::string port_str = MprpcApplication::GetInstance().GetConfig().load("rpc_server_port");
  // uint16_t port = std::stoi(port_str);

  //从zookeeper从取出结点
  ZkClient zkCli;
  zkCli.Start();

  std::string path = "/"+service_name+"/"+method_name;

  std::string host;
  host = zkCli.GetData(path.c_str());
  if(host == ""){
    controller->SetFailed("查找不到该方法");
    return;
  }

  auto idx = host.find(":");
  if(idx == -1){
      controller->SetFailed(path + "address is invalid!");
      return ;
  }
  std::string server_ip = host.substr(0, idx);
  uint16_t server_port = atoi(host.substr(idx+1, host.size() - idx).c_str());


  struct sockaddr_in address;
  address.sin_family = AF_INET;
  address.sin_port= htons(server_port);
  address.sin_addr.s_addr = inet_addr(server_ip.c_str());

  if(connect(socketfd, (struct sockaddr*)(&address), sizeof(address)) == -1){
    char buf[500];
    snprintf(buf, 500, "connect 失败,error is %d",errno);
    controller->SetFailed(buf);
    close(socketfd);
    return;
  }

  //将数据发送出去
  if(-1 == send(socketfd, send_rpc_str.c_str(), send_rpc_str.size(), 0)){
    char buf[500];
    snprintf(buf, 500, "数据send 失败,err is %d",errno);
    controller->SetFailed(buf);
    close(socketfd);
    return;
  }

  char buf[1024] = {0};
  ssize_t recv_size = 0;
  if(0 == (recv_size = recv(socketfd,buf,1024,0))){
    controller->SetFailed("接收信息失败");
    close(socketfd);
    return;
  }

  response->ParseFromArray(buf,recv_size );
}