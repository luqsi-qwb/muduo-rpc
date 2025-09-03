#include "../include/InetAddress.h"
#include"../include/logger.h"
#include <cstdint>
#include <cstring>
#include <netinet/in.h>
#include <string>


InetAddress::InetAddress(uint16_t port,const std::string &ip){
    memset(&addr_,0,sizeof(addr_));//清空一下
    addr_.sin_family = AF_INET;
    addr_.sin_port = htons(port);
    addr_.sin_addr.s_addr = inet_addr(ip.c_str());
    Log::debug("Ip is{} and port is{}",ip,port);
}


std::string InetAddress::toIp()const{
    char buf[64];
    return inet_ntop(AF_INET,&addr_.sin_addr,buf,sizeof(buf));
}

std::string InetAddress::toIpPort()const{
    char buf[64];
    inet_ntop(AF_INET,&addr_.sin_addr,buf,sizeof(buf));
    size_t end = strlen(buf);
    uint16_t port = ntohs(addr_.sin_port);
    sprintf(buf+end,":%u",port);
    return buf;
}

uint16_t InetAddress::toPort()const{
    return ntohs(addr_.sin_port);
}


const sockaddr_in* InetAddress::getSockAddr()const{
    return &addr_;
}