#pragma once
//封装socket一系列操作
#include "InetAddress.h"

class Socket {
public:
  explicit Socket(int sockfd) : sockfd_(sockfd) {}
  ~Socket();

  //获取sockfd
  int fd() const { return sockfd_ ;}
  //bind
  void bindAddress(const InetAddress &localaddr);
  //listen
  void listen();
  //accept
  int accept(InetAddress* peeraddr);
  //设置半关闭
  void shutdownWrite();
  void setTcpNoDelay(bool on);
  void setReuseAddr(bool on);
  void setReusePort(bool on);
  void setKeepAlive(bool on);

private:
  const int sockfd_;
};