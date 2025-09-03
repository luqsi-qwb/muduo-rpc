#include "../include/logger.h"
#include <cstddef>
#include <ios>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <stdexcept>
#include <utility>
#include <vector>

void LogQueue::push(const std::string&msg){//插入数据
    std::lock_guard<std::mutex>locker(mtx_);
    queue_.push(msg);
    cond_.notify_one();
    return;
}

bool LogQueue::pop(std::string &msg){
    std::unique_lock<std::mutex>locker(mtx_);
    while(queue_.empty()&&!isShutdowm_){//如果队列为空但是没有关闭队列就继续等待数据
        cond_.wait(locker);
    }
    if(isShutdowm_&&queue_.empty()){//如果关闭队列并且队列内容为空
        return false;
    }
    msg = queue_.front();
    queue_.pop();
    return true;
}

void LogQueue::Shutdown(){
    std::lock_guard<std::mutex>locker(mtx_);
    isShutdowm_= true;
    cond_.notify_all();
}

Logger::Logger():exit_flag_(false){
    
}

Logger::~Logger(){
    exit_flag_ =true;
    log_queue_.Shutdown();
    if(work_thread_.joinable()){
        work_thread_.join();
    } 
    if(log_file_.is_open()){
        log_file_.close();
    }
}

//初始化日志库，只有进行初始化才可以进行写日志
void Logger::Init(const std::string& filepath){
    if(log_file_.is_open()){
        log_file_.close();
    }
    log_file_.open(filepath,std::ios::out | std::ios::app);
    if(!log_file_.is_open()){
        throw std::runtime_error("日志文件无法打开");
    }

    //开启线程处理
    work_thread_ = std::thread(&Logger::processQueue,this);

}

void Logger::processQueue(){
    std::string msg= "";
    while(log_queue_.pop(msg)){
        log_file_<<msg<<std::endl;
    }
}

Logger* Logger::GetInstance(){
    static Logger logger;
    return &logger;
}



