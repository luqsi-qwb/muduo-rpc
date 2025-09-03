#pragma once
#include "noncopyable.h"
#include <atomic>
#include <condition_variable>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <mutex>
#include <ostream>
#include <queue>
#include <sstream>
#include <string>
#include <thread>
#include <utility>
/*
 * 采取现代c++新特新实现一个异步日志系统
 * 生产者消费者模型 互斥锁 模板折叠 条件变量
 */

//辅助函数：将单个参数转换为字符串
template <typename T> std::string to_string_helper(T &&arg) {
  std::ostringstream os;
  os << std::forward<T>(arg); //万能转换，不管他为左值还是右值
  return os.str();            //将字节流转换为字符串
}

//辅助函数：获取当前时间
inline std::string getCurrentTime() {
    auto now = std::chrono::system_clock::now();
    std::time_t now_time = std::chrono::system_clock::to_time_t(now);
    char buffer[100];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M%X", std::localtime(&now_time));
    return std::string(buffer);
}

//线程安全的日志队列 使用条件变量和互斥锁
class LogQueue {
public:
  LogQueue() : isShutdowm_(false) {}
  void push(const std::string &msg);
  bool pop(std::string &msg);

  void Shutdown();

private:
  std::condition_variable cond_;
  std::mutex mtx_;
  std::queue<std::string> queue_;
  bool isShutdowm_;
};

/*
    设计思想：生产者消费者模型，初始化日志库之后就可以一直使用，直到当前程序结束运行
    改进方向：1：当日志信息满了之后创建自动创建另外的日志文件，当多少天之后自动创建另外的文件存入信息
             2：采取多线程的方式，也就是多消费者，也可以采取多生产者方式
             3: 设计随时关闭打开状态
*/
enum LogLevel {
  DEBUG = 0,
  INFO,
  ERROR
};


class Logger : public noncopyable { //将他实现为单例类
public:
  ~Logger();
  static Logger *GetInstance();

  void Init(const std::string &filepath =
                "./log.txt"); //初始化日志库,指定日志保存文件

  // 日志接口：支持带格式字符串的日志
  template <typename... Args>
  void log(LogLevel log_level,const std::string &format, Args &&...args) {
    std::string log_level_str;
    switch (log_level) {
    case LogLevel::DEBUG:
      log_level_str = "[DEBUG] ";
      break;
    case LogLevel::INFO:
      log_level_str = "[INFO] ";
      break;
    case LogLevel::ERROR:
      log_level_str = "[ERROR] ";
      break;
    }
    log_queue_.push(log_level_str+formatMessage(format, std::forward<Args>(args)...));
  }

private:
  Logger();
  void processQueue();

  //格式化字符串
  template <typename... Args>
  std::string formatMessage(const std::string &format, Args &&...args) {
    std::vector<std::string> arg_strings = {to_string_helper(
        std::forward<Args>(args))...}; //使用原样转换，并且转换为字符串
    std::ostringstream oss;
    size_t arg_index = 0;
    size_t pos = 0;
    size_t placeholder;

    placeholder = format.find("{}", pos);
    // “hello {}”,name,"I am{}",myname格式
    while (placeholder != std::string::npos) { //如果找不到位置就结束
      oss << format.substr(pos, placeholder - pos);

      if (arg_index < arg_strings.size()) {
        oss << arg_strings[arg_index++];
      } else {
        oss << "{}"; //如果没有对应的参数便保留{}
      }
      pos = placeholder + 2; //跳过{}
      placeholder = format.find("{}", pos);
    }

    //添加剩余字符串
    oss << format.substr(pos);

    //后续还有参数就全部加进去
    while (arg_index < arg_strings.size()) {
      oss << arg_strings[arg_index++];
    }
    return "["+getCurrentTime()+"] "+oss.str();
  }

  LogQueue log_queue_;
  std::thread work_thread_;
  std::ofstream log_file_;
  std::atomic<bool> exit_flag_;
};

// 现代C++方式：使用命名空间
namespace Log {
    template<typename... Args>
    inline void debug(const std::string& format, Args&&... args) {
        Logger::GetInstance()->log(LogLevel::DEBUG, format, std::forward<Args>(args)...);
    }
    
    template<typename... Args>
    inline void info(const std::string& format, Args&&... args) {
        Logger::GetInstance()->log(LogLevel::INFO, format, std::forward<Args>(args)...);
    }
    
    template<typename... Args>
    inline void error(const std::string& format, Args&&... args) {
        Logger::GetInstance()->log(LogLevel::ERROR, format, std::forward<Args>(args)...);
    }

        template<typename... Args>
    inline void fctal(const std::string& format, Args&&... args) {
        Logger::GetInstance()->log(LogLevel::ERROR, format, std::forward<Args>(args)...);
        exit(-1);
    }

}

