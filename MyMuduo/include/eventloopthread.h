#pragma once
#include "Thread.h"
#include "noncopyable.h"
#include <condition_variable>
#include <functional>
#include <mutex>
#include <string>

class EventLoop;

class EventLoopThread : public noncopyable {
public:
  using ThreadInitCallback = std::function<void(EventLoop *)>;

  EventLoopThread(const ThreadInitCallback &cb = ThreadInitCallback(),
                  const std::string &name = std::string());
  ~EventLoopThread();

  EventLoop *startLoop(); //开启反应堆

private:
  void threadFunc(); //线程的工作函数

  EventLoop *loop_;
  Thread thread_;
  bool exiting_;
  std::mutex mtx_;
  std::condition_variable cond_;
  ThreadInitCallback callback_;
};