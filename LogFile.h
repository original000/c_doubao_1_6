#ifndef LOGFILE_H
#define LOGFILE_H

#include <string>
#include <memory>
#include <mutex>
#include <ctime>

class AppendFile {
public:
    explicit AppendFile(const std::string& filename);
    ~AppendFile();

    void append(const char* logline, size_t len);
    void flush();
    off_t writtenBytes() const;

private:
    size_t write(const char* logline, size_t len);
    
    FILE* fp_;
    char buffer_[65536];
    off_t written_bytes_;
};

// StringArg类已移除，直接使用std::string

class LogFile {
public:
    LogFile(const std::string& basename,
            size_t roll_size,
            bool thread_safe = true,
            int flush_interval = 3,
            int check_every_n = 1024);
    
    ~LogFile();

    void append(const char* logline, int len);
    void flush();
    bool rollFile();

private:
    static std::string getLogFileName(const std::string& basename, time_t* now);
    
    void append_unlocked(const char* logline, int len);
    
    // 清理7天前的旧日志文件
    void removeOldLogs(const std::string& basename, time_t now);

    const std::string basename_;
    const size_t roll_size_;
    const int flush_interval_;
    const int check_every_n_;
    
    int count_;
    
    std::unique_ptr<std::mutex> mutex_;
    time_t start_of_period_;
    time_t last_roll_;
    time_t last_flush_;
    std::unique_ptr<AppendFile> file_;
    
    const static int kRollPerSeconds_ = 60 * 60 * 24; // 一天
};

#endif // LOGFILE_H