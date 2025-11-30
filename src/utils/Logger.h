#pragma once
#include <string>
#include <mutex>
#include <queue>
#include <thread>
#include <fstream>
#include <atomic>

namespace shortlink {

enum class LogLevel {
    INFO,
    WARNING,
    ERROR,
    DEBUG
};

class Logger {
public:
    Logger(const std::string& log_file = "shortlink.log");
    ~Logger();
    
    static Logger& getInstance();
    
    void log(LogLevel level, const std::string& message);
    void info(const std::string& message);
    void warning(const std::string& message);
    void error(const std::string& message);
    void debug(const std::string& message);
    
private:
    void workerThread();
    std::string levelToString(LogLevel level);
    std::string getCurrentTime();
    
    std::string log_file_;
    std::queue<std::string> log_queue_;
    std::mutex queue_mutex_;
    std::condition_variable cv_;
    std::atomic<bool> running_;
    std::thread worker_;
    std::ofstream file_;
};

#define LOG_INFO(msg) Logger::getInstance().info(msg)
#define LOG_WARNING(msg) Logger::getInstance().warning(msg)
#define LOG_ERROR(msg) Logger::getInstance().error(msg)
#define LOG_DEBUG(msg) Logger::getInstance().debug(msg)

} // namespace shortlink
