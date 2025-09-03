#include "../include/acceptor.h"
#include <asm-generic/errno-base.h>
#include <cerrno>
#include <iostream>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include"../include/logger.h"

//返回一个非阻塞的套接字
static int createNonblocking(){
    int socked = socket(AF_INET, SOCK_STREAM|SOCK_NONBLOCK|SOCK_CLOEXEC, IPPROTO_TCP);
    if(socked<0){
        Log::fctal("{}：{}：{} listen sockte create faild {}", __FILE__,__FUNCTION__,__LINE__,errno);
    }
    return socked;
}

Acceptor::Acceptor(EventLoop *loop, const InetAddress &listenAddr, bool reuseport)
    : loop_(loop)
    , acceptSocket_(createNonblocking())
    , acceptChannel_(loop, acceptSocket_.fd())
    , listenning_(false)
{
    acceptSocket_.setReuseAddr(true);
    acceptSocket_.setReusePort(true);
    acceptSocket_.bindAddress(listenAddr);
    // TcpServer::start() => Acceptor.listen() 如果有新用户连接 要执行一个回调(accept => connfd => 打包成Channel => 唤醒subloop)
    // baseloop监听到有事件发生 => acceptChannel_(listenfd) => 执行该回调函数
    acceptChannel_.setReadCallback(
        std::bind(&Acceptor::handleRead, this));
}

Acceptor::~Acceptor(){
    acceptChannel_.disableAll();
    acceptChannel_.remove();
}

void Acceptor::listen(){
    std::cout<<"Acceptor::listen()"<<std::endl;
    listenning_ = true;
    Log::info("Acceptor::listen() - {}", acceptSocket_.fd());
    acceptSocket_.listen();
    acceptChannel_.enableReading();
}


//有事件发生就是有新用户连接进来了
void Acceptor::handleRead(){
    Log::info("Acceptor::handleRead() - {}", acceptSocket_.fd());
    InetAddress peerAddr;
    int confd = acceptSocket_.accept(&peerAddr);
    if(confd>= 0){
        if(NewConnectionCallback_){
            NewConnectionCallback_(confd,peerAddr);//轮询找到subloop，唤醒并分发当前最新的客户端channel
        }else{
            close(confd);
        }
    }
    else{
         Log::error("{}：{}：{} accept faild {}", __FILE__,__FUNCTION__,__LINE__,errno);
         if(errno == EMFILE ){
            Log::error("{}：{}：{} socket reached limit", __FILE__,__FUNCTION__,__LINE__);
         }
    }
}