#pragma once
#include "channel.h"
#include "poller.h"
#include <sys/epoll.h>
#include <vector>

//对epool进行的封装
class EpollPoller : public Poller {
public:
  EpollPoller(EventLoop *loop);
  ~EpollPoller();
  Timestamp poll(int timeoutMs, ChannelList *activeChannels) override;
  void removeChannel(Channel *channel) override;
  void updateChannel(Channel *channel) override;

private:
  static const int kInitEventListSize = 16;

  void fillActiveChannels(int numEvents, ChannelList *activeChannels);
  //更新通道,实际就是对epoll_ctl进行的封装
  void update(int operation, Channel *channel);
  using EventList = std::vector<epoll_event>;
  int epollfd_;
  EventList events_; //用来保存返回的文件描述符的事件集
};