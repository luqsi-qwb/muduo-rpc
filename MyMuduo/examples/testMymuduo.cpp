//测试一下自己实现的muduo库
#include "MyMuduo/TcpServer.h"
#include "MyMuduo/eventloop.h"
#include "MyMuduo/logger.h"
#include <iostream>

class EchoServer {
public:
  EchoServer(EventLoop *Loop, const InetAddress &addr)
      : server_(Loop, addr, "EchoServer"), loop_(Loop) {}

  void start() {
    server_.setConnectionCallback(
        std::bind(&EchoServer::onConnection, this, std::placeholders::_1));
    server_.setMessageCallback(
        std::bind(&EchoServer::onMessage, this, std::placeholders::_1,
                  std::placeholders::_2, std::placeholders::_3));
    server_.setThreadnum(4);
    server_.start();
  }

  void onConnection(const TcpConnectionPtr &conn) {
    if (conn->connected()) {
      std::cout<<"有连接到来"<<std::endl;
      Log::info("EchoServer - {} -> {} is online",
                conn->peerAddress().toIpPort().c_str(),
                conn->localAddress().toIpPort().c_str());
    } else {
      Log::info("EchoServer - {} -> {} is offline",
                conn->peerAddress().toIpPort().c_str(),
                conn->localAddress().toIpPort().c_str());
    }
  }

  void onMessage(const TcpConnectionPtr &conn, Buffer *buf, Timestamp time) {
    std::cout<<"有消息到来"<<std::endl;
    std::string msg = buf->retrieveAllAsString();
    Log::info("EchoServer - received {} bytes from {} at {}", msg.size(),
              conn->peerAddress().toIpPort().c_str(), time.toString().c_str());
    conn->send(msg);
  }

private:
  TcpServer server_;
  EventLoop *loop_;
};

int main() {
  // 初始化日志系统
  Logger::GetInstance()->Init("./test.log");
  EventLoop loop;
  InetAddress addr(8888);
  EchoServer server(&loop, addr);
  server.start();
  loop.loop();
  return 0;
}
