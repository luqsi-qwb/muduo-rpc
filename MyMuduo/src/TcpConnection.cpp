#include "../include/TcpConnection.h"

#include "../include/eventloop.h"
#include "../include/socket.h"
#include "../include/channel.h"
#include"../include/logger.h"
#include <functional>
#include <sys/socket.h>
#include <cassert>


static EventLoop* CheckLoopNotNull(EventLoop* loop){
    if(loop==nullptr){
        Log::fctal("TcpConnection::ctor loop is null!");
    }
    return loop;
}


TcpConnection::TcpConnection(EventLoop* loop,
                             const std::string& name,
                             int sockfd,
                             const InetAddress& localAddr,
                             const InetAddress& peerAddr)
    :loop_(CheckLoopNotNull(loop)),
    name_(name),
    state_(kConnecting),
    reading_(true),
    socket_(new Socket(sockfd)),
    channel_(new Channel(loop,sockfd)),
    localAddr_(localAddr),
    peerAddr_(peerAddr),
    highWaterMark_(64*1024*1024)
{
    channel_->setReadCallback(std::bind(&TcpConnection::handleRead,this,std::placeholders::_1));
    channel_->setWriteCallback(std::bind(&TcpConnection::handleWrite,this));
    channel_->setCloseCallback(std::bind(&TcpConnection::handleClose,this));
    channel_->setErrorCallback(std::bind(&TcpConnection::handleError,this));
    //设置channel的回调函数
    Log::info("TcpConnection::ctor{} at fd={}",name_.c_str(),sockfd);
    socket_->setKeepAlive(true);//设置底层的sockfd的keepalive属性
}

TcpConnection::~TcpConnection(){
    Log::info("TcpConnection::dtor {} at fd={}",name_.c_str(),channel_->fd());
    //TcpConnection析构的时候，channel_也会析构，channel析构会将fd从poller中删除掉
    //channel析构会关闭fd
}

void TcpConnection::handleRead(Timestamp receiveTime)
{
    int savedErrno = 0;
    ssize_t n = inputBuffer_.readFd(channel_->fd(), &savedErrno);
    if(n>0){
        //执行回调操作
        messageCallback_(shared_from_this(), &inputBuffer_, receiveTime);

    }else if(n==0){
        handleClose();
    }else{
        errno = savedErrno;
        Log::error("TcpConnection::handleRead ");
        handleError();
    }
}

void TcpConnection::handleWrite(){
    if(channel_->isWriting()){
        int savedErrno = 0;
        ssize_t n = outputBuffer_.writeFd(channel_->fd(), &savedErrno);
        if(n>0){
            outputBuffer_.retrieve(n);
            if(outputBuffer_.readableBytes()==0){
                channel_->disableWriting();
                if(writeCompleteCallback_){
                    loop_->queueInLoop(std::bind(writeCompleteCallback_,shared_from_this()));
                }
                if(state_==kDisconnecting){
                    shutdownInLoop();
                }
            }
        }
    }   
    else{
        Log::error("TcpConnection fd={} is down, no more writing",channel_->fd());
    }
}

void TcpConnection::handleClose()
{
    Log::info("TcpConnection::handleClose fd={} state={}",channel_->fd(),(int)state_);
    setState(kDisconnected);
    channel_->disableAll();

    TcpConnectionPtr connPtr(shared_from_this());
    connectionCallback_(connPtr); // 连接回调
    closeCallback_(connPtr);     // 执行关闭连接的回调 执行的是TcpServer::removeConnection回调方法   // must be the last line
}


//处理错误
void TcpConnection::handleError(){
    int optval;
    socklen_t   optlen = sizeof optval;
    int err = 0;
    if(::getsockopt(channel_->fd(),SOL_SOCKET,SO_ERROR,&optval,&optlen)<0){
        err = errno;
    }else{
        err = optval;
    }
    Log::error("TcpConnection::handleError name:{} - SO_ERROR :{}",name_.c_str(),err);
}

void TcpConnection::send(const std::string &message){
    if(state_ == kConnected){
        if(loop_->isInLoopThread()){
            sendInLoop(message);
        }else{
            loop_->runInloop(std::bind(&TcpConnection::sendInLoop,this,message));
        }
    }else{
        Log::error("TcpConnection::send  not connected, give up sending");
    }
}


void TcpConnection::sendInLoop(const std::string &message){
    ssize_t nwrote = 0;
    size_t remaining  = message.size();
    bool faultError = false;

    if(state_ == kDisconnected){
        Log::error("TcpConnection::sendInLoop  disconnected, give up sending");
        return;
    }

    //之前没有数据需要发送,第一次发送数据
    if(!channel_->isWriting() && outputBuffer_.readableBytes()==0){
        nwrote = ::write(channel_->fd(),message.data(),message.size());
        if(nwrote>=0){
            remaining = message.size() - nwrote;
            if(remaining==0 && writeCompleteCallback_){
                loop_->queueInLoop(std::bind(writeCompleteCallback_,shared_from_this()));
            }
        }else{
            nwrote = 0;
            if(errno!=EWOULDBLOCK){
                Log::error("TcpConnection::sendInLoop");
                if(errno==EPIPE || errno==ECONNRESET){ //SIGPIPE  ECONNRESET  客户端重置连接
                    faultError = true;
                }
            }
        }
    }

    assert(remaining<=message.size());
    if(!faultError && remaining>0){
        size_t oldLen = outputBuffer_.readableBytes();
        if(oldLen + remaining >= highWaterMark_ 
            && oldLen < highWaterMark_
            && highWaterMarkCallback_){
                loop_->queueInLoop(std::bind(highWaterMarkCallback_,shared_from_this(),oldLen + remaining));
        }   
        outputBuffer_.append(message.data()+nwrote,remaining);
        if(!channel_->isWriting()){
            channel_->enableWriting();
        }
    }   
}

void TcpConnection::connectEstablished(){
    setState(kConnected);
    channel_->tie(shared_from_this());
    channel_->enableReading();
    
    connectionCallback_(shared_from_this());
}

void TcpConnection::connectDestroyed(){
    if(state_==kConnected){
        setState(kDisconnected);
        channel_->disableAll();//关闭channel所有事件
        connectionCallback_(shared_from_this());
    }
    channel_->remove();
}

void TcpConnection::shutdown(){
    if(state_ == kConnected){
        setState(kDisconnecting);
        loop_->runInloop(std::bind(&TcpConnection::shutdownInLoop,this));
    }
} 

void TcpConnection::shutdownInLoop(){
    if(!channel_->isWriting()){//outputBuffer_中没有数据了
        socket_->shutdownWrite();
    }
}



