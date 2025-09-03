#pragma once
//纯虚基类,Epoll、Poll都可以继承，从而实现两种io多路复用
#include "./noncopyable.h"
#include "./Timestamp.h"
#include <unordered_map>
#include <vector>

class Channel;
class EventLoop;

class Poller : public noncopyable {
public:
  using ChannelList = std::vector<Channel *>;

  Poller(EventLoop *loop);
  virtual ~Poller() = default;

  //给所有IO多路复用保留统一的接口
  virtual Timestamp poll(int timeoutMs, ChannelList *activeChannels) = 0;

  virtual void updateChannel(Channel *channel) = 0;
  virtual void removeChannel(Channel *channel) = 0;
  //判断参数是否在当前Poller中
  bool hasChannel(Channel *channel) const;

  // EventPoller通过该接口获取默认的IO复用的具体实现
  static Poller *newDefaultPoller(EventLoop *loop);

protected:
  using ChannelMap = std::unordered_map<int, Channel *>;
  ChannelMap channels_;

private:
  EventLoop *ownerLoop_;
};