#include "../include/channel.h"
#include"../include/logger.h"
#include <memory>
#include <sys/epoll.h>
#include "../include/eventloop.h"

const int Channel::kNoneEvent = 0;
const int Channel::kReadEvent = EPOLLIN | EPOLLPRI;
const int Channel::kWriteEvent = EPOLLOUT;

Channel::Channel(EventLoop *loop, int fd)
    : loop_(loop), fd_(fd), events_(0), revents_(0),tied_(false),index_(-1) {}

Channel::~Channel() {}

void Channel::tie(const std::shared_ptr<void> &obj) {
  tie_ = obj;
  tied_ = true;
}

void Channel::update() {
  loop_->updateChannel(this);
}

void Channel::remove() {
  loop_->removeChannel(this);
}

void Channel::handleEvent(Timestamp receiveTime) {
  if (tied_) {
    std::shared_ptr<void>guard = tie_.lock();//将弱指针转换为强指针，转成成功说明连接还存在
    if (guard) {
        handleEventWithGuard(receiveTime);
    }
  } else {
    handleEventWithGuard(receiveTime);
  }
}

void Channel::handleEventWithGuard(Timestamp receiveTime) {
  Log::info("产生的事件类型为{}", revents_);

  if (revents_ & EPOLLIN) { //读事件
    if (readCallback_) {
      readCallback_(receiveTime);
    }
  }
  if (revents_ & EPOLLOUT) { //写事件
    if (writeCallback_) {
      writeCallback_();
    }
  }
  if (revents_ & EPOLLERR) { //错误事件
    if (errorCallback_) {
      errorCallback_();
    }
  }
  if ((revents_ & EPOLLHUP) && !(revents_ & EPOLLIN)) { //挂起事件
    if (closeCallback_) {
      closeCallback_();
    }
  }
}