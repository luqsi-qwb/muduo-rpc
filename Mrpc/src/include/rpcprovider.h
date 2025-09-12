#pragma once
#include <functional>
#include <google/protobuf/service.h>
#include <muduo/base/Timestamp.h>
#include <muduo/net/Buffer.h>
#include <muduo/net/Callbacks.h>
#include <muduo/net/EventLoop.h>
#include <muduo/net/TcpConnection.h>
#include <string>
#include <unordered_map>

class RpcProvider {
public:
  void NotifyService(google::protobuf::Service *service);

  void run();

private:
  void connectioncallback(const muduo::net::TcpConnectionPtr &);
  void messagecallback(const muduo::net::TcpConnectionPtr &,
                       muduo::net::Buffer *, muduo::Timestamp);
  void SendRpcResponse(const muduo::net::TcpConnectionPtr &,google::protobuf::Message *);                    

  struct ServiceInfo {
    google::protobuf::Service *service;
    std::unordered_map<std::string, const google::protobuf::MethodDescriptor *>
        method_map;
  };
  std::unordered_map<std::string, ServiceInfo> service_map;

  muduo::net::EventLoop eventLoop_;
};

