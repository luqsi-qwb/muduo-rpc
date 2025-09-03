#pragma once
#include "logger.h"
#include "Timestamp.h"
#include "channel.h"
#include "currentthread.h"
#include "noncopyable.h"
#include "poller.h"
#include <atomic>
#include <functional>
#include <memory>
#include <mutex>
#include <sched.h>
#include <vector>

class Channel;
class Poller;

//封装一个反应堆
class EventLoop : public noncopyable {
public:
  using Functor = std::function<void()>;

  EventLoop();
  ~EventLoop();

  void loop(); //开始事件循环
  void quit(); //关闭事件循环

  Timestamp pollReturnTime() { return pollReturnTime_; };

  //在当前loop执行
  void runInloop(Functor cb);
  //把上层注册的回调函数cb放入队列当值，唤醒loop所在的线程执行cb
  void queueInLoop(Functor cb);

  //通过eventfd唤醒loop所在的线程
  void wakeup();

  // EventLoop的方法->Poller的方法
  void updateChannel(Channel *channel);
  void removeChannel(Channel *channel);


  //判断EventLoop对象是否在自己的线程当中
  bool isInLoopThread() const { return threadId_ == currentthread::tid(); };

private:
  //给eventfd返回的文件描述符wakeup_绑定的事件回调
  //有事件发生的时候，调用该方法可以读取wakeupfd_8字节，同时唤醒阻塞的epoll_wai
  void handleReq();
  void doPendingFunctors(); //执行上层回调

  using ChannelList = std::vector<Channel *>;
  ChannelList activeChannels_; //触发的channel

  std::atomic<bool> looping_; //原子操作
  std::atomic<bool> quit_;    // 标识退出loop循环

  const pid_t threadId_; //记录当前反应堆是哪个线程创建的

  Timestamp pollReturnTime_; // Poller返回事件的channel的时间点
  std::unique_ptr<Poller> poller_;

  int wakeupfd_; //线程之间进行传递文件描述符,主线程反应堆监听连接事件，需要将事件传递给子反应堆
  std::unique_ptr<Channel> wakeupChannel_;

  std::atomic<bool> callingPendingFunctions_; //表示当前loop是否有执行的回调操作
  std::vector<Functor> pendingFuntors_; //存储loop需要执行的所有回调操作
  std::mutex mutex_;
};