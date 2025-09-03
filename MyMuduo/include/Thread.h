#pragma once
#include <string>
#include <sys/types.h>
#include <thread>
#include <memory>
#include <functional>
#include <atomic>
#include "noncopyable.h"

class Thread:public noncopyable{
public:
    using ThreadFunc = std::function<void()>;
    Thread(ThreadFunc func,const std::string &name = std::string());
    ~Thread();

    void start();
    void join();

    bool started(){return started_;}

    pid_t tid()const{return tid_;}

    const std::string &name()const{return name_;}

    static int numCreated(){return numCreated_;}


private:
    void setDefaultName();

    bool joined_;//判断是否需要等待线程
    bool started_;
    pid_t tid_;

    std::shared_ptr<std::thread>thread_;
    ThreadFunc func_;
    std::string name_;
    static std::atomic<int> numCreated_;//记录创建了多少线程
};