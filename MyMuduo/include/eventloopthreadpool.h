#pragma once
//线程池的封装
#include "channel.h"
#include "eventloopthread.h"
#include "noncopyable.h"
#include <memory>
#include <string>
#include <vector>

class EventLoop;
class EventLoopThreadPool : public noncopyable {
public:
  using ThreadInitCallback = std::function<void(EventLoop *)>;
  EventLoopThreadPool(EventLoop* baseloop,
                      const std::string &name = std::string());
    ~EventLoopThreadPool();

    void setThreadnum(int threadnum){threadnum_ = threadnum;}
    //启动线程池
    void start(const ThreadInitCallback& cb = ThreadInitCallback());

    EventLoop* getNextLoop();
    std::vector<EventLoop*>getAllLoop();

    bool started()const{return started_;}
    const std::string& name()const{return name_;}

private:
  EventLoop *baseloop_; // MainReactor
  int threadnum_;       //线程数量
  int next_;            //指向下一个线程
  bool started_;        //标志线程池是否开启
  std::string name_;    //线程池的名字

  std::vector<std::unique_ptr<EventLoopThread>> threads_;
  std::vector<EventLoop *> loops_;
};