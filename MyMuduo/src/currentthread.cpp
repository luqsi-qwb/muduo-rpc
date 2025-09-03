#include "../include/currentthread.h"
#include <sched.h>
#include <sys/syscall.h>
#include <unistd.h>


namespace currentthread
{
    __thread int t_cachedTid = 0;

    void cacheTid()
    {
        if (t_cachedTid == 0)
        {
            t_cachedTid = static_cast<pid_t>(::syscall(SYS_gettid));
        }
    }
}