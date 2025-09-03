#pragma once
//将地址进行封装
#include <cstdint>
#include <netinet/in.h> 
#include <arpa/inet.h> 
#include <string>
#include "logger.h"


//默认只支持ip地址
class InetAddress{
public:
    explicit InetAddress(uint16_t port = 8080,const std::string &ip = "127.0.0.1");//添加关键字，防止隐式转换
    InetAddress(const sockaddr_in &addr):addr_(addr){}
    std::string toIp() const;
    std::string toIpPort() const;
    uint16_t toPort() const;
    const sockaddr_in* getSockAddr() const;
    void setSockaddr(sockaddr_in& addr){addr_ = addr;};

private:
    sockaddr_in addr_;
};