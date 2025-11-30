#include "Logger.h"
#include <iostream>
#include <chrono>
#include <iomanip>

namespace shortlink {

Logger::Logger(const std::string& log_file)
    : log_file_(log_file), running_(true) {
    // 打开日志文件
    file_.open(log_file_, std::ios::out | std::ios::app);
    if (!file_.is_open()) {
        std::cerr << "Failed to open log file: " << log_file_ << std::endl;
    }
    
    // 启动工作线程
    worker_ = std::thread(&Logger::workerThread, this);
}

Logger::~Logger() {
    // 停止工作线程
    running_ = false;
    cv_.notify_one();
    if (worker_.joinable()) {
        worker_.join();
    }
    
    // 关闭文件
    if (file_.is_open()) {
        file_.close();
    }
}

Logger& Logger::getInstance() {
    static Logger instance;
    return instance;
}

void Logger::log(LogLevel level, const std::string& message) {
    std::string log_entry = getCurrentTime() + " [" + levelToString(level) + "] " + message;
    
    {   
        std::lock_guard<std::mutex> lock(queue_mutex_);
        log_queue_.push(log_entry);
    }
    
    cv_.notify_one();
}

void Logger::info(const std::string& message) {
    log(LogLevel::INFO, message);
}

void Logger::warning(const std::string& message) {
    log(LogLevel::WARNING, message);
}

void Logger::error(const std::string& message) {
    log(LogLevel::ERROR, message);
}

void Logger::debug(const std::string& message) {
    log(LogLevel::DEBUG, message);
}

void Logger::workerThread() {
    while (running_) {
        std::string log_entry;
        
        {   
            std::unique_lock<std::mutex> lock(queue_mutex_);
            cv_.wait(lock, [this] { 
                return !running_ || !log_queue_.empty(); 
            });
            
            if (!running_ && log_queue_.empty()) {
                break;
            }
            
            if (!log_queue_.empty()) {
                log_entry = std::move(log_queue_.front());
                log_queue_.pop();
            }
        }
        
        if (!log_entry.empty()) {
            // 输出到控制台
            std::cout << log_entry << std::endl;
            
            // 输出到文件
            if (file_.is_open()) {
                file_ << log_entry << std::endl;
                file_.flush();
            }
        }
    }
    
    // 处理剩余的日志
    while (!log_queue_.empty()) {
        std::string log_entry = std::move(log_queue_.front());
        log_queue_.pop();
        
        std::cout << log_entry << std::endl;
        if (file_.is_open()) {
            file_ << log_entry << std::endl;
        }
    }
    
    if (file_.is_open()) {
        file_.flush();
    }
}

std::string Logger::levelToString(LogLevel level) {
    switch (level) {
        case LogLevel::INFO:    return "INFO";
        case LogLevel::WARNING: return "WARNING";
        case LogLevel::ERROR:   return "ERROR";
        case LogLevel::DEBUG:   return "DEBUG";
        default:                return "UNKNOWN";
    }
}

std::string Logger::getCurrentTime() {
    auto now = std::chrono::system_clock::now();
    auto now_c = std::chrono::system_clock::to_time_t(now);
    
    std::tm tm_now;
#ifdef _WIN32
    localtime_s(&tm_now, &now_c);
#else
    localtime_r(&now_c, &tm_now);
#endif
    
    std::stringstream ss;
    ss << std::put_time(&tm_now, "%Y-%m-%d %H:%M:%S");
    
    // 添加毫秒
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()).count() % 1000;
    ss << "." << std::setw(3) << std::setfill('0') << ms;
    
    return ss.str();
}

} // namespace shortlink
