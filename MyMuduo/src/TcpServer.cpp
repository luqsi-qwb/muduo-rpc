#include "../include/TcpServer.h"
#include"../include/logger.h"

#include <cstddef>
#include <cstring>
#include <functional>
#include <iostream>
#include <netinet/in.h>
#include <stdio.h>
#include <cassert>

static EventLoop *CheckLoopNotNull(EventLoop *loop) {
  if (loop == NULL) {
    Log::fctal("{} {} {},Mainloop is null", __func__, __FILE__, __LINE__);
  }
  return loop;
}

TcpServer::TcpServer(EventLoop *loop, const InetAddress &listenAddr,
                     const std::string &nameArg, Option option)
    : loop_(CheckLoopNotNull(loop)), ipPort_(listenAddr.toIpPort()),
      name_(nameArg),
      acceptor_(new Acceptor(loop, listenAddr, option == kReusePort)),
      threadPool_(new EventLoopThreadPool(loop, name_)), connectionCallback_(),
      messageCallback_(), started_(0), nextConnId_(1) {
  acceptor_->setNewConnectionCallback(
      std::bind(&TcpServer::newConnection, this, std::placeholders::_1,
                std::placeholders::_2)); //有新连接时的回调
  Log::info("TcpServer::ctor[{}] -{}", name_, ipPort_);
}


TcpServer::~TcpServer()
{
    for(auto &item : connections_)
    {
        TcpConnectionPtr conn(item.second);
        item.second.reset();    // 把原始的智能指针复位 让栈空间的TcpConnectionPtr conn指向该对象 当conn出了其作用域 即可释放智能指针指向的对象
        // 销毁连接
        conn->getLoop()->runInloop(
            std::bind(&TcpConnection::connectDestroyed, conn));
    }
}


//设置一下线程池的数量也是subloop的数量
void TcpServer::setThreadnum(int numThreads) {
    assert(0 <= numThreads);
   threadPool_->setThreadnum(numThreads);
}
void TcpServer::start() {
    if(started_++ == 0){
        threadPool_->start(threadInitCallback_); //开启subloop线程池
        std::cout<<"TcpServer::start()"<<std::endl;
        loop_->runInloop(std::bind(&Acceptor::listen,acceptor_.get()));//开启监听
    }
}

//有新连接时的回调,创建一个TcpConnection对象,采取轮询的方式选择一个subloop，并且唤醒subloop
void TcpServer::newConnection(int sockfd, const InetAddress &peerAddr) {
    Log::info("TcpServer::newConnection - sockfd:{} from {}", sockfd, peerAddr.toIpPort());
    EventLoop *ioLoop = threadPool_->getNextLoop(); //轮询算法，选择一个subloopEvent
    char buf[64];   
    snprintf(buf, sizeof buf, "-%s#%d", ipPort_.c_str(), nextConnId_);
    ++nextConnId_;
    std::string connName = name_ + buf;

    Log::info("TcpServer::newConnection [{}] - new connection [{}] from {}",
              name_, connName, peerAddr.toIpPort());
    sockaddr_in local;
    ::memset(&local, 0, sizeof(local));
    socklen_t addrlen = sizeof(local);
    if (::getsockname(sockfd, (sockaddr *)&local, &addrlen) < 0) {
        Log::error("sockets::getLocalAddr");
    }
    InetAddress localAddr(local);

    //创建一个TcpConnection对象
    TcpConnectionPtr conn(new TcpConnection(ioLoop, connName, sockfd, localAddr,
                                            peerAddr));
    connections_[connName] = conn; //加入到连接列表中

    conn->setConnectionCallback(connectionCallback_); //有新连接时的回调
    conn->setMessageCallback(messageCallback_);       //有消息来临的回调
    conn->setWriteCompleteCallback(writeCompleteCallback_); //消息发送完成后的回调
    conn->setCloseCallback(
        std::bind(&TcpServer::removeConnection, this,
                  std::placeholders::_1)); //连接断开时的回调

    ioLoop->runInloop(std::bind(&TcpConnection::connectEstablished, conn)); //唤醒subloop，执行连接建立后的回调 
}

void TcpServer::removeConnection(const TcpConnectionPtr &conn) {
    //在mainloop中执行
    loop_->runInloop(std::bind(&TcpServer::removeConnectionInloop, this, conn));
}


void TcpServer::removeConnectionInloop(const TcpConnectionPtr &conn)
{
    Log::info("TcpServer::removeConnectionInloop [{}] - connection {}",
              name_, conn->name());
    connections_.erase(conn->name());
    EventLoop *ioLoop = conn->getLoop();
    ioLoop->queueInLoop(
        std::bind(&TcpConnection::connectDestroyed, conn));
}