#include "../include/eventloop.h"
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iostream>
#include <memory>
#include <mutex>
#include <sys/eventfd.h>
#include <unistd.h>
#include <vector>

//防止一个线程创建多个eventloop
__thread EventLoop *t_loopInThisThread = nullptr;

// 定义默认的Poller IO复用接口的超时时间
const int kPollTimeMs = 10000; // 10000毫秒 = 10秒钟

int createEventfd() {
  int efd = eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
  if (efd == -1) {
    Log::fctal("创建eventfd失败");
    return -1;
  }
  return efd;
}

EventLoop::EventLoop()
    : looping_(false), quit_(false), threadId_(currentthread::tid()),
      poller_(Poller::newDefaultPoller(this)), wakeupfd_(createEventfd()),
      callingPendingFunctions_(false),
      wakeupChannel_(new Channel(this, wakeupfd_)) {
  if (t_loopInThisThread) {
    Log::fctal("当前线程{} 已经创建了EventLoop", currentthread::t_cachedTid);
  } else {
    t_loopInThisThread = this;
  }

  wakeupChannel_->setReadCallback(
      std::bind(&EventLoop::handleReq, this)); //给唤醒线程绑定回调
  wakeupChannel_->enableReading();             //往epoll注册
}

EventLoop::~EventLoop() {
  wakeupChannel_->disableAll();
  wakeupChannel_->remove();
  close(wakeupfd_);
  t_loopInThisThread = nullptr;
}

void EventLoop::loop() {
  looping_ = true;
  quit_ = false;
  Log::info("EventLoop is looping");

  while (!quit_) {
    pollReturnTime_ = poller_->poll(kPollTimeMs, &activeChannels_);

    for (auto &channel :activeChannels_){
      channel->handleEvent(pollReturnTime_);
    }

    doPendingFunctors();//执行回调
  }

  Log::info("EventLoop is end");

  looping_ = false;
}

//如果一个线程调用其他线程的quit需要将他从wait阻塞状态唤醒过来
void EventLoop::quit(){
  quit_ = true;

  if(!isInLoopThread()){
    wakeup();
  }
}

//被唤醒之后执行的回调函数
void EventLoop::handleReq() {
  //随便读取8字节数据
  uint64_t one = 1;
  int n = read(wakeupfd_, &one, sizeof(one));
  if (n < sizeof(one)) {
    Log::debug("EventLoop::handleRead() reads {} bytes instead of 8", n);
  }
}

//唤醒操作
void EventLoop::wakeup(){
  uint64_t one =1;
  int n = write(wakeupfd_, &one, sizeof(one));
  if(n < sizeof(one)){
    Log::debug("EventLoop::handleRead() reads {} bytes instead of 8", n);
  }
}

//线程之间进行传递chanel的关键函数
void EventLoop::runInloop(Functor cb){//如果是在当前线程就执行回调操作，如果不在就放在队列当中，这个队列是用eventfd进行模拟的
  if(isInLoopThread()){
    cb();
  }else{
    queueInLoop(cb);
  }
}

void EventLoop::queueInLoop(Functor cb){
  {
    std::unique_lock<std::mutex>locker(mutex_);
    pendingFuntors_.push_back(cb);
  }

  if(!isInLoopThread()|| callingPendingFunctions_){//如果不是在当前线程执行的话，还有这个EventLoop正在执行回调操作的话需要进行唤醒
    wakeup();
  }
}

void EventLoop::doPendingFunctors(){
  callingPendingFunctions_ = true;
  std::vector<Functor>Functions;

  //减小锁临界区的范围，提高了并发的效率，这里设计的很有妙处
  {
    std::unique_lock<std::mutex>locker(mutex_);
    Functions.swap(pendingFuntors_);
  }

  for(const auto &fun: Functions){
    fun();//执行需要回调的操作
  }

  callingPendingFunctions_ = false;
}



void EventLoop::updateChannel(Channel *channel) {
  poller_->updateChannel(channel);
}
void EventLoop::removeChannel(Channel *channel) {
  poller_->removeChannel(channel);
}
