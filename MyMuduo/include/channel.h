#pragma once
#include "./noncopyable.h"
#include "./Timestamp.h"
#include <functional>
#include <memory>
//封装文件描述符，监听事件，回调事件函数 reactor里面的event和eventhandler的整合

class EventLoop; //事件循环，反应堆器，前置声明

class Channel : public noncopyable {
public:
  using EventCallback = std::function<void()>;
  using ReadEventCallback = std::function<void(Timestamp)>;

  Channel(EventLoop *loop, int fd);
  ~Channel();
  //设置回调函数操作
  void setReadCallback(ReadEventCallback cb) { readCallback_ = std::move(cb); }
  void setWriteCallback(EventCallback cb) { writeCallback_ = std::move(cb); }
  void setErrorCallback(EventCallback cb) { errorCallback_ = std::move(cb); }
  void setCloseCallback(EventCallback cb) { closeCallback_ = std::move(cb); }

  //设置fd相应的事件状态,相当于epool_ctl add delete
  void enableReading() {
    events_ |= kReadEvent;
    update();
  }
  void disableReading() {
    events_ &= ~kReadEvent;
    update();
  }
  void enableWriting() {
    events_ |= kWriteEvent;
    update();
  }
  void disableWriting() {
    events_ &= ~kWriteEvent;
    update();
  }
  void disableAll() {
    events_ = kNoneEvent;
    update();
  }
  //返回fd当前事件状态
  bool isNoneEvent() const { return events_ == kNoneEvent; }
  bool isReading() const { return events_ & kReadEvent; }
  bool isWriting() const { return events_ & kWriteEvent; }

  void setRevents(int revents) { revents_ = revents; }; //返回发生的事件
  int events() const { return events_; } //返回当前监听的事件
  int fd() const { return fd_; }         //返回当前的文件描述符

  void handleEvent(Timestamp receiveTime); //当事件发生的时候需要进行处理事件，交给反应堆来使用
  void handleEventWithGuard(Timestamp receiveTime);

  void tie(const std::shared_ptr<void>
               &obj); //当tcp连接断开时，需要将连接的指针保存起来，方便后续处理

  int getIndex() const { return index_; }
  void setIndex(int index) { index_ = index; }
  void remove(); //让reactor中删除掉当前的channel

private:
  //声明了几个当前的事件状态
  static const int kNoneEvent;
  static const int kReadEvent;
  static const int kWriteEvent;

  void update(); //给事件分发器进行更新

  EventLoop *loop_;
  int fd_;      //处理的文件描述符
  int events_;  ///监听的事件
  int revents_; //实际发生的事件

  //保护回调安全
  std::weak_ptr<void> tie_;
  bool tied_;

  int index_; //标志着当前channel在epoll里面的状态

  //回调操作，读写操作，错误操作，退出操作 to do:写事件后续需要补充定时器
  ReadEventCallback readCallback_;
  EventCallback writeCallback_;
  EventCallback errorCallback_;
  EventCallback closeCallback_;
};