#include "../include/eventloopthread.h"
#include "../include/eventloop.h"
#include <cstddef>
#include <functional>
#include <iostream>
#include <mutex>
#include <utility>

EventLoopThread::EventLoopThread(const ThreadInitCallback &cb,
                                 const std::string &name)
    : loop_(nullptr),
      thread_(std::bind(&EventLoopThread::threadFunc, this), name),
      callback_(cb), mtx_(), cond_() {}

EventLoopThread::~EventLoopThread() {
  exiting_ = true;
  if (loop_) {
    loop_->quit();  //关闭反应堆
    thread_.join(); //等待反应堆的关闭
  }
}

EventLoop *EventLoopThread::startLoop() {
  thread_.start();
  EventLoop *loop = nullptr;
  {
    std::unique_lock<std::mutex> lock(mtx_);
    cond_.wait(lock, [this]() { return loop_ != nullptr; });
    loop = loop_;
  }
  return loop;
}

void EventLoopThread::threadFunc() { //给线程调用的函数
  EventLoop loop;

  //执行外界传入的回调函数，外界可能要对反应堆进行一些操作
  if (callback_) {
    callback_(&loop);
  }
  
  {
    std::unique_lock<std::mutex> lock(mtx_);
    loop_ = &loop;
    cond_.notify_one();
  }
  loop.loop(); //开启反应堆
  std::unique_lock<std::mutex> lock(mtx_);
  loop_ = nullptr;
}
