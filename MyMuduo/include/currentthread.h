#pragma once
//封装了一下获取当前线程pid功能
#include <unistd.h>
#include <sys/syscall.h>

namespace  currentthread{
    extern __thread int  t_cachedTid;//__thread的作用这个全局变量变成每个线程各有一份

    void cacheTid();//获取线程tid

    inline int tid() // 内联函数只在当前文件中起作用
    {
        if (__builtin_expect(t_cachedTid == 0, 0)) // __builtin_expect 是一种底层优化 此语句意思是如果还未获取tid 进入if 通过cacheTid()系统调用获取tid
        {
            cacheTid();
        }
        return t_cachedTid;
    }
}