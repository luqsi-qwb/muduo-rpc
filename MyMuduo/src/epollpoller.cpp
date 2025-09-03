#include "../include/epollpoller.h"
#include"../include/logger.h"
#include <asm-generic/errno-base.h>
#include <cerrno>
#include <sys/epoll.h>
#include <string.h>
#include <unistd.h>
#include "../include/Timestamp.h"

const int kNew = -1;//代表着当前channel还未添加到epoll中
const int kAdded = 1;//代表着当前channel已经添加到epoll中
const int kDeleted = 2;//代表izer当前channel已经从epoll中删除

EpollPoller::EpollPoller(EventLoop* loop):Poller(loop),events_(kInitEventListSize){
    epollfd_ = epoll_create(::epoll_create1(EPOLL_CLOEXEC));
    if(epollfd_ <0){
        Log::error("epoll create falid,err is  {}", errno);
    }
}


EpollPoller::~EpollPoller(){
    ::close(epollfd_);
}

//对epoll进行的封装
Timestamp EpollPoller::poll(int timeoutMs, ChannelList *activeChannels){
    Log::debug("fun is{},total count is{} ", __FUNCTION__,channels_.size());
    
    int numEvents  = epoll_wait(epollfd_, &*events_.begin(), static_cast<int>(events_.size()), timeoutMs);
    int saveError = errno;
    Timestamp now(Timestamp::now());

    if(numEvents >0){
        Log::info("{} events happened",numEvents );
        fillActiveChannels(numEvents, activeChannels);
        if(numEvents == events_.size()){
            events_.resize(events_.size()*2);
        }
    }else if(numEvents == 0){
        Log::debug("{} timeout", timeoutMs);
    }else{
        if(saveError != EINTR ){
            errno = saveError;
             Log::error("EPollPoller::poll() error!");
        }
    }
    return now;
}

void EpollPoller::updateChannel(Channel *channel){
    const int index = channel->getIndex();
    Log::debug("func{},fd is{},events is{},index is{}",__FUNCTION__,channel->fd(),channel->events(),index);

    if(index == kNew || index == kDeleted){
        if(index == kNew){
            int fd = channel->fd();
            channels_[fd] = channel;
        }else{

        }
        channel->setIndex(kAdded);
        update(EPOLL_CTL_ADD, channel);
    }else if(index == kAdded){//已经添加了的话
        if(channel->isNoneEvent()){
            update(EPOLL_CTL_DEL, channel);
            channel->setIndex(kDeleted);
        }else{
            update(EPOLL_CTL_MOD, channel);
        }
    }
}

//将channel从当前epoll中移除
void EpollPoller::removeChannel(Channel *channel){
    int fd = channel->fd();
    channels_.erase(fd);
    
    int index = channel->getIndex();
    if(index == kAdded){
        update(EPOLL_CTL_DEL, channel);
    }
    channel->setIndex(kNew);
}

void EpollPoller::update(int operation,Channel *channel){
    epoll_event ev;
    memset(&ev, 0, sizeof(ev));
    ev.events = channel->events();
    ev.data.ptr = channel;

    if(epoll_ctl(epollfd_, operation, channel->fd(), &ev)==-1){
        if (operation == EPOLL_CTL_DEL)
        {
            Log::error("epoll_ctl del error:{}\n", errno);
        }
        else
        {
           Log::error("epoll_ctl add/mod error:{}\n", errno);
        }
    }
}

//填写活跃的连接
void EpollPoller::fillActiveChannels(int numEvents, ChannelList *activeChannels){
    for(int i = 0 ;i<numEvents;i++){
        Channel* channel = static_cast<Channel*>(events_[i].data.ptr);
        channel->setRevents(events_[i].events);
        activeChannels->push_back(channel);
    }
}
