#pragma  once
//对listenfd进行的封装
#include "InetAddress.h"
#include "channel.h"
#include "socket.h"
#include "noncopyable.h"
#include <algorithm>
#include <functional>
#include <new>

class EventLoop;

class Acceptor{
public:
    using NewConnectionCallback = std::function<void(int socked,const InetAddress&)>;

    Acceptor(EventLoop* loop,const InetAddress&listenAddr,bool reuseport);
    ~Acceptor();
    //设置新连接的回调函数
    void setNewConnectionCallback(const NewConnectionCallback&cb){NewConnectionCallback_ = std::move(cb);}
    //判断是否在监听
    bool listenning()const{return listenning_;}
    //监听本地端口
    void listen();
private:
    void handleRead();//处理新用户的连接事件

    EventLoop* loop_;//baseloop
    Socket acceptSocket_;//处理新连接的socket
    Channel acceptChannel_;
    
    NewConnectionCallback NewConnectionCallback_;//新连接的回调函数
    bool listenning_;//是否在监听
};