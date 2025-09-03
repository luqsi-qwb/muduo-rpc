#pragma  once
#include "noncopyable.h"
#include "callbacks.h"
#include "InetAddress.h"
#include "buffer.h"
#include "Timestamp.h"
#include "socket.h"


#include <algorithm>
#include <cstddef>
#include <memory>
#include <atomic>
#include <string>
#include <utility>


class EventLoop;
class Socket;
class Channel;

//运行在某个subLoop线程中
class TcpConnection:public noncopyable,public std::enable_shared_from_this<TcpConnection>{
public:
    TcpConnection(EventLoop* loop,
                  const std::string& name,
                  int sockfd,
                  const InetAddress& localAddr,
                  const InetAddress& peerAddr);
    ~TcpConnection();

    EventLoop* getLoop()const{return loop_;}
    const std::string& name ()const{return name_;}
    const InetAddress& localAddress()const{return localAddr_;}
    const InetAddress& peerAddress()const{return peerAddr_;}

    bool connected()const{return state_==kConnected;}
    bool disconnected()const{return state_==kDisconnected;}

    void send(const std::string& message);//发送数据
    void shutdown();//关闭连接

    void setConnectionCallback(const ConnectionCallback&cb){connectionCallback_ = cb;}
    void setMessageCallback(const MessageCallback& cb){messageCallback_ = cb;}
    void setWriteCompleteCallback(const WriteCompleteCallback& cb){writeCompleteCallback_ = cb;}
    void setHighWaterMarkCallback(const HighWaterMarkCallback& cb,size_t highWaterMark){
        highWaterMarkCallback_ = cb;
        highWaterMark_ = highWaterMark;
    }
    void setCloseCallback(const CloseCallback& cb){closeCallback_ = std::move(cb);}

    void connectEstablished();//连接建立
    void connectDestroyed();//连接销毁

private:
    enum StateE { kDisconnected, kConnecting, kConnected, kDisconnecting };

    void handleRead(Timestamp receiveTime);//读事件
    void handleWrite();//写事件
    void handleClose();//关闭事件
    void handleError();//错误事件

    void sendInLoop(const std::string& message);//在当前loop中发送数据
    void shutdownInLoop();//在当前loop中关闭连接
    void setState(StateE s){state_ = s;} //设置连接状态

    EventLoop* loop_;//某个subLoop
    std::atomic<int>state_;//连接状态
    const std::string name_;//连接名称
    bool reading_;//是否正在读数据

    std::unique_ptr<Socket>socket_;
    std::unique_ptr<Channel>channel_;

    const InetAddress localAddr_;//本地地址
    const InetAddress peerAddr_;//对端地址 

    ConnectionCallback connectionCallback_;//有新连接时的回调
    MessageCallback messageCallback_;//消息来临时的回调
    WriteCompleteCallback writeCompleteCallback_;//消息发送完成后的回调
    HighWaterMarkCallback highWaterMarkCallback_;
    CloseCallback closeCallback_;//连接关闭时的回调
    size_t  highWaterMark_;//高水位标志
    
    Buffer inputBuffer_;//读缓冲区
    Buffer outputBuffer_;//写缓冲区
};