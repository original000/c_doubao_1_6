#ifndef ASYNCLOGGER_H
#define ASYNCLOGGER_H

#include <string>
#include <vector>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <atomic>
#include <memory>
#include <cassert>
#include "LogStream.h"

// 前向声明
class LogFile;

// 单生产者多消费者无锁队列 (MPSC)
template<typename T>
class MPSCQueue {
public:
    explicit MPSCQueue(size_t buffer_size = 1024) : 
        buffer_(new T[buffer_size]), 
        buffer_mask_(buffer_size - 1),
        head_(0), 
        tail_(0) {
        // 确保buffer_size是2的幂
        assert((buffer_size & (buffer_size - 1)) == 0);
    }

    ~MPSCQueue() {
        delete[] buffer_;
    }

    bool push(const T& item) {
        const size_t head = head_.load(std::memory_order_relaxed);
        const size_t next_head = head + 1;
        
        if ((next_head & buffer_mask_) == tail_.load(std::memory_order_acquire)) {
            return false; // 队列已满
        }
        
        buffer_[head & buffer_mask_] = item;
        head_.store(next_head, std::memory_order_release);
        return true;
    }

    bool pop(T& item) {
        const size_t tail = tail_.load(std::memory_order_relaxed);
        
        if (tail == head_.load(std::memory_order_acquire)) {
            return false; // 队列为空
        }
        
        item = buffer_[tail & buffer_mask_];
        tail_.store(tail + 1, std::memory_order_release);
        return true;
    }

private:
    T* buffer_;
    const size_t buffer_mask_;
    std::atomic<size_t> head_;
    std::atomic<size_t> tail_;
};

// 日志项
struct LogItem {
    std::string message;
    time_t timestamp;
    int level;
};

// 异步日志器
class AsyncLogger {
public:
    enum LogLevel {
        TRACE,
        DEBUG,
        INFO,
        WARN,
        ERROR,
        FATAL
    };

    AsyncLogger(const std::string& basename, 
                size_t roll_size = 100 * 1024 * 1024, // 100MB
                int flush_interval = 3);
    
    ~AsyncLogger();

    // 启动日志线程
    void start();
    
    // 停止日志线程
    void stop();
    
    // 添加日志
    void append(const char* logline, int len, LogLevel level = INFO);

private:
    // 后台线程函数
    void threadFunc();
    
    // 刷新日志
    void flush();
    
    // 格式化日志
    std::string formatLog(const LogItem& item);

    const std::string basename_;
    const size_t roll_size_;
    const int flush_interval_;
    
    std::atomic<bool> running_;
    std::thread thread_;
    std::mutex mutex_;
    std::condition_variable cond_;
    
    std::unique_ptr<LogFile> log_file_;
    MPSCQueue<LogItem> queue_;
    
    static const char* level_str_[];
};

// 全局异步日志器实例
extern AsyncLogger* g_async_logger;

// 日志宏定义
#define LOG_INFO if (g_async_logger) g_async_logger->append
#define LOG_WARN if (g_async_logger) g_async_logger->append
#define LOG_ERROR if (g_async_logger) g_async_logger->append

#endif // ASYNCLOGGER_H