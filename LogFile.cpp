#include "LogFile.h"
#include <stdio.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <algorithm>
#include <fstream>
#include <cassert>
#include <cstring>

// Windows平台兼容性宏
#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#define mkdir(path, mode) _mkdir(path)
#else
#include <unistd.h>
#endif

AppendFile::AppendFile(const std::string& filename)
    : fp_(::fopen(filename.c_str(), "a")), // Windows不支持'ae'模式
      written_bytes_(0) {
    assert(fp_);
    ::setvbuf(fp_, buffer_, _IOFBF, sizeof buffer_); // 使用标准的setvbuf
}

AppendFile::~AppendFile() {
    ::fclose(fp_);
}

void AppendFile::append(const char* logline, size_t len) {
    size_t n = write(logline, len);
    size_t remain = len - n;
    while (remain > 0) {
        size_t x = write(logline + n, remain);
        if (x == 0) {
            int err = ferror(fp_);
            if (err) {
                fprintf(stderr, "AppendFile::append() failed %s\n", strerror(err));
            }
            break;
        }
        n += x;
        remain = len - n;
    }
    written_bytes_ += len;
}

void AppendFile::flush() {
    ::fflush(fp_);
}

size_t AppendFile::write(const char* logline, size_t len) {
    // Windows不支持fwrite_unlocked，使用标准的fwrite
    return ::fwrite(logline, 1, len, fp_);
}

off_t AppendFile::writtenBytes() const {
    return written_bytes_;
}

LogFile::LogFile(const std::string& basename,
                 size_t roll_size,
                 bool thread_safe,
                 int flush_interval,
                 int check_every_n)
    : basename_(basename.c_str()),
      roll_size_(roll_size),
      flush_interval_(flush_interval),
      check_every_n_(check_every_n),
      count_(0),
      mutex_(thread_safe ? new std::mutex : NULL),
      start_of_period_(0),
      last_roll_(0),
      last_flush_(0) {
    assert(basename_.find('/') == std::string::npos);
    rollFile();
}

LogFile::~LogFile() {
}

void LogFile::append(const char* logline, int len) {
    if (mutex_) {
        std::lock_guard<std::mutex> lock(*mutex_);
        append_unlocked(logline, len);
    } else {
        append_unlocked(logline, len);
    }
}

void LogFile::flush() {
    if (mutex_) {
        std::lock_guard<std::mutex> lock(*mutex_);
        file_->flush();
    } else {
        file_->flush();
    }
}

void LogFile::append_unlocked(const char* logline, int len) {
    file_->append(logline, len);
    
    if (static_cast<size_t>(file_->writtenBytes()) > roll_size_) {
        rollFile();
    } else {
        ++count_;
        if (count_ >= check_every_n_) {
            count_ = 0;
            time_t now = ::time(NULL);
            time_t this_period = now / kRollPerSeconds_ * kRollPerSeconds_;
            if (this_period != start_of_period_) {
                rollFile();
            } else if (now - last_flush_ > flush_interval_) {
                last_flush_ = now;
                file_->flush();
            }
        }
    }
}

bool LogFile::rollFile() {
    time_t now = 0;
    std::string filename = getLogFileName(basename_, &now);
    time_t start = now / kRollPerSeconds_ * kRollPerSeconds_;
    
    if (now > last_roll_) {
        last_roll_ = now;
        last_flush_ = now;
        start_of_period_ = start;
        file_.reset(new AppendFile(filename));
        // 清理旧日志
        removeOldLogs(basename_, now);
        return true;
    }
    return false;
}

std::string LogFile::getLogFileName(const std::string& basename, time_t* now) {
    std::string filename;
    filename.reserve(basename.size() + 64);
    filename = basename;
    
    char timebuf[32];
    struct tm tm;
    *now = time(NULL);
    localtime_s(&tm, now); // Windows安全版本
    
    strftime(timebuf, sizeof timebuf, ".log.%Y%m%d", &tm);
    filename += timebuf;
    
    return filename;
}

void LogFile::removeOldLogs(const std::string& basename, time_t now) {
    // 清理7天前的日志文件
    const int kDaysToKeep = 7;
    const time_t cutoff = now - kDaysToKeep * kRollPerSeconds_;
    
    // 获取当前目录
    std::string current_dir = ".";
    
    #ifdef _WIN32
    WIN32_FIND_DATA find_data;
    std::string search_pattern = basename + ".log.*";
    HANDLE hFind = FindFirstFile(search_pattern.c_str(), &find_data);
    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            if (find_data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                continue;
            }
            
            std::string filename = find_data.cFileName;
            // 尝试解析文件名中的日期
            if (filename.size() >= 12) {
                const char* date_part = filename.c_str() + filename.rfind(".log.") + 5;
                if (strlen(date_part) == 8) {
                    // 解析日期
                            int year, month, day;
                            if (sscanf(date_part, "%4d%2d%2d", &year, &month, &day) == 3) {
                                struct tm tm_date;
                                // 显式初始化所有必要字段
                                tm_date.tm_sec = 0;
                                tm_date.tm_min = 0;
                                tm_date.tm_hour = 0;
                                tm_date.tm_mday = day;
                                tm_date.tm_mon = month - 1;
                                tm_date.tm_year = year - 1900;
                                tm_date.tm_wday = 0;
                                tm_date.tm_yday = 0;
                                tm_date.tm_isdst = -1;
                                
                                time_t file_time = mktime(&tm_date);
                                if (file_time < cutoff) {
                                    DeleteFile(filename.c_str());
                                }
                            }
                }
            }
        } while (FindNextFile(hFind, &find_data));
        FindClose(hFind);
    }
    #else
    // Linux版本的实现可以放在这里
    DIR* dir = opendir(current_dir.c_str());
    if (dir) {
        struct dirent* de;
        while ((de = readdir(dir)) != NULL) {
            std::string filename = de->d_name;
            if (filename.find(basename.c_str()) == 0 && 
                filename.find(".log.") != std::string::npos) {
                // 解析日期部分...
                // 与Windows版本类似的逻辑
            }
        }
        closedir(dir);
    }
    #endif
}