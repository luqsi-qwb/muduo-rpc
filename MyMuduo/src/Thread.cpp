#include "../include/Thread.h"
#include <atomic>
#include <cstdio>
#include <memory>
#include <thread>
#include <semaphore.h>
#include "../include/currentthread.h"

std::atomic<int> Thread::numCreated_ (0);

Thread::Thread(ThreadFunc func, const std::string &name)
    : started_(false)
    , joined_(false)
    , tid_(0)
    , func_(std::move(func))
    , name_(name)
{
    setDefaultName();
}

Thread::~Thread(){
    if(!joined_&&started_){
        thread_->detach();//将线程进行分离，主线程结束，子线程强制结束
    }
}

void Thread::start(){
    started_ = true;
    
    sem_t sem;
    sem_init(&sem, false, 0);
    thread_ = std::make_shared<std::thread>([&](){
        tid_ = currentthread::tid();
        sem_post(&sem);
        func_();
    });

    sem_wait(&sem);//等待获取线程pid为止
}

void Thread::join(){
    if(!joined_){
        joined_ = true;
        thread_->join();
    }
}

void Thread::setDefaultName(){
    int num = ++numCreated_;
    if(name_.empty()){
        char buf[30];
        snprintf(buf, sizeof(buf), "Thread %d",num);
        name_ = buf;
    }
}