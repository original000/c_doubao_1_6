#include "AsyncLogger.h"
#include "LogFile.h"
#include <assert.h>
#include <iostream>

// Windows平台gettimeofday兼容性实现
#ifdef _WIN32
#include <winsock2.h>
#include <windows.h>

// 检查是否已经定义了timeval
#ifndef _TIMEVAL_DEFINED
#define _TIMEVAL_DEFINED
struct timeval {
    long tv_sec;
    long tv_usec;
};
#endif

// 不需要自定义timezone结构体，使用系统定义的

int gettimeofday(struct timeval* tp, struct timezone* tzp) {
    time_t clock;
    struct tm tm;
    SYSTEMTIME wtm;
    
    GetLocalTime(&wtm);
    tm.tm_year = wtm.wYear - 1900;
    tm.tm_mon = wtm.wMonth - 1;
    tm.tm_mday = wtm.wDay;
    tm.tm_hour = wtm.wHour;
    tm.tm_min = wtm.wMinute;
    tm.tm_sec = wtm.wSecond;
    tm.tm_isdst = -1;
    
    clock = mktime(&tm);
    tp->tv_sec = clock;
    tp->tv_usec = wtm.wMilliseconds * 1000;
    
    // 忽略tzp参数
    (void)tzp;
    
    return 0;
}
#else
#include <sys/time.h>
#endif

const char* AsyncLogger::level_str_[] = {
    "[TRACE]",
    "[DEBUG]",
    "[INFO] ",
    "[WARN] ",
    "[ERROR]",
    "[FATAL]"
};

AsyncLogger* g_async_logger = nullptr;

AsyncLogger::AsyncLogger(const std::string& basename,
                         size_t roll_size,
                         int flush_interval)
    : basename_(basename),
      roll_size_(roll_size),
      flush_interval_(flush_interval),
      running_(false),
      log_file_(new LogFile(basename, roll_size)) {
}

AsyncLogger::~AsyncLogger() {
    if (running_) {
        stop();
    }
}

void AsyncLogger::start() {
    running_ = true;
    thread_ = std::thread(&AsyncLogger::threadFunc, this);
    
    // 等待线程启动
    std::unique_lock<std::mutex> lock(mutex_);
    while (!running_) {
        cond_.wait(lock);
    }
}

void AsyncLogger::stop() {
    running_ = false;
    cond_.notify_one();
    if (thread_.joinable()) {
        thread_.join();
    }
}

void AsyncLogger::append(const char* logline, int len, LogLevel level) {
    LogItem item;
    item.message.assign(logline, len);
    item.timestamp = time(nullptr);
    item.level = level;
    
    if (!queue_.push(item)) {
        // 队列满了，直接写入文件
        std::string formatted = formatLog(item);
        log_file_->append(formatted.c_str(), formatted.size());
    } else {
        cond_.notify_one();
    }
}

std::string AsyncLogger::formatLog(const LogItem& item) {
    char time_buf[64];
    struct tm tm;
    localtime_s(&tm, &item.timestamp); // Windows安全版本
    
    // 格式化时间：2025-04-05 18:23:45.123
    strftime(time_buf, sizeof(time_buf), "%Y-%m-%d %H:%M:%S", &tm);
    
    // 获取毫秒部分
    char ms_buf[10];
    struct timeval tv;
    gettimeofday(&tv, NULL);
    snprintf(ms_buf, sizeof(ms_buf), ".%03d", static_cast<int>(tv.tv_usec / 1000));
    
    std::string formatted;
    formatted.reserve(strlen(time_buf) + strlen(ms_buf) + 10 + item.message.size());
    formatted += time_buf;
    formatted += ms_buf;
    formatted += " ";
    formatted += level_str_[item.level];
    formatted += " ";
    formatted += item.message;
    formatted += "\n";
    
    return formatted;
}

void AsyncLogger::threadFunc() {
    assert(running_ == true);
    
    // 通知主线程已经启动
    {{
        std::unique_lock<std::mutex> lock(mutex_);
        // 这里只是为了确保线程已经启动
    }}
    
    std::vector<LogItem> buffer;
    buffer.reserve(1024);
    
    time_t last_flush = time(nullptr);
    
    while (running_) {
        assert(buffer.empty());
        
        // 批量获取日志项
        LogItem item;
        while (queue_.pop(item)) {
            buffer.push_back(item);
        }
        
        // 写入日志文件
        for (const auto& log_item : buffer) {
            std::string formatted = formatLog(log_item);
            log_file_->append(formatted.c_str(), formatted.size());
        }
        buffer.clear();
        
        // 检查是否需要刷新
        time_t now = time(nullptr);
        if (now - last_flush > flush_interval_) {
            log_file_->flush();
            last_flush = now;
        }
        
        // 等待新的日志或者超时
        if (running_ && buffer.empty()) {
            std::unique_lock<std::mutex> lock(mutex_);
            cond_.wait_for(lock, std::chrono::seconds(flush_interval_));
        }
    }
    
    // 确保所有剩余的日志都被写入
    LogItem item;
    while (queue_.pop(item)) {
        std::string formatted = formatLog(item);
        log_file_->append(formatted.c_str(), formatted.size());
    }
    log_file_->flush();
}