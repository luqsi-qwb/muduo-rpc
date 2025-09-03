cmake_minimum_required(VERSION 3.0)
project(mymuduo)

#设置动态库的路径
set(LIBRARY_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/lib/)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

#设置调试信息以及启动c11语言标准
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g -std=c++11")

set(SRC_LIST
    src/acceptor.cpp
    src/buffer.cpp
    src/channel.cpp
    src/currentthread.cpp
    src/epollpoller.cpp
    src/eventloop.cpp
    src/eventloopthread.cpp
    src/eventloopthreadpool.cpp
    src/InetAddress.cpp
    src/poller.cpp
    src/socket.cpp
    src/TcpConnection.cpp
    src/TcpServer.cpp
    src/Thread.cpp
    src/logger.cpp
)

#编译生成动态库
add_library(mymuduo SHARED ${SRC_LIST})

