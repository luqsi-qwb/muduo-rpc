#include "../include/eventloopthreadpool.h"
#include <cstdio>
#include <iostream>
#include <memory>
#include <vector>


EventLoopThreadPool::EventLoopThreadPool(EventLoop* baseloop,const std::string& name):
baseloop_(baseloop),threadnum_(0),next_(0),started_(false),name_(name){
}

EventLoopThreadPool::~EventLoopThreadPool(){

}

void EventLoopThreadPool::start(const ThreadInitCallback&cb){
    started_ = true;
    for(int i= 0;i<threadnum_;i++){
        char buf[32+name_.size()];
        snprintf(buf, sizeof(buf), "%s%d",name_.c_str(),i);
        EventLoopThread* t = new EventLoopThread(cb,buf);
        threads_.push_back(std::unique_ptr<EventLoopThread>(t));
        loops_.push_back(t->startLoop());//运行起来并且返回loop
    }

    if(threadnum_ == 0&& cb){
        cb(baseloop_);
    }
    std::cout<<"EventLoopThreadPool::start()"<<std::endl;
}

//采取轮询的方式返回Reactor
EventLoop*EventLoopThreadPool::getNextLoop(){
    EventLoop* loop = baseloop_;

    if(!loops_.empty()){
        loop = loops_[next_++];
        if(next_ == loops_.size() ){
            next_ = 0;
        }
    }
    return loop;
}

//返回全部
std::vector<EventLoop*>EventLoopThreadPool::getAllLoop(){
    if(loops_.empty()){
        return std::vector<EventLoop*>(1,baseloop_);
    }
    return loops_;
}