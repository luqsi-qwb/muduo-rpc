#pragma once

#include "eventloopthreadpool.h"
#include "InetAddress.h"
#include "TcpConnection.h"
#include "acceptor.h"
#include "callbacks.h"
#include "eventloop.h"
#include "noncopyable.h"

#include <functional>
#include <memory>
#include <string>
#include <unordered_map>

class TcpServer : public noncopyable {
public:
  using ThreadInitCallback = std::function<void(EventLoop *)>; //线程初始化函数
  using TcpConnectionPtr = std::shared_ptr<TcpConnection>;

  enum Option {
    kNoReusePort,
    kReusePort,
  };
  TcpServer(EventLoop *loop, const InetAddress &listenAddr,
            const std::string &nameArg, Option option = kNoReusePort);
  ~TcpServer();

  void setThreadInitCallback(const ThreadInitCallback &cb) {
    threadInitCallback_ = cb;
  }
  void setConnectionCallback(const ConnectionCallback &cb) {
    connectionCallback_ = cb;
  }
  void setMessageCallback(const MessageCallback &cb) { messageCallback_ = cb; }
  void setWriteCompleteCallback(const WriteCompleteCallback &cb) {
    writeCompleteCallback_ = cb;
  }

  //设置subloop的个数
  void setThreadnum(int numThreads);

  //开启服务器监听
  void start();

  EventLoop *getLoop() const { return loop_; }
  const std::string &ipPort() const { return ipPort_; }
  const std::string &name() const { return name_; }

private:
  void newConnection(int sockfd,
                     const InetAddress &peerAddr);    //有新连接时的回调
  void removeConnection(const TcpConnectionPtr &conn); //连接断开时的回调
  void removeConnectionInloop(
      const TcpConnectionPtr &conn); //在IO线程中执行断开连接的回调

  EventLoop *loop_;
  const std::string ipPort_;
  const std::string name_;
  std::unique_ptr<Acceptor> acceptor_; //运行在mainloop，监听新连接
  std::shared_ptr<EventLoopThreadPool> threadPool_; // subloop线程池

  ConnectionCallback connectionCallback_;       //有新连接时的回调
  MessageCallback messageCallback_;             //有消息来临的回调
  WriteCompleteCallback writeCompleteCallback_; //消息发送完成后的回调
  ThreadInitCallback threadInitCallback_;       //线程初始化回调

  std::atomic<int> started_; //原子操作，记录服务器是否启动
  int nextConnId_;           //下一个连接的id

  using ConnectionMap = std::unordered_map<std::string, TcpConnectionPtr>;
  ConnectionMap connections_; //保存所有的连接
};