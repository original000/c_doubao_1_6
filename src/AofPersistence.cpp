#include "AofPersistence.h"
#include <iostream>
#include <chrono>
#include <sstream>
#include <vector>

#ifdef WINDOWS
#include <io.h>
#include <fcntl.h>
#else
#include <unistd.h>
#endif

AofPersistence::AofPersistence(Database& db, Command& cmd, const std::string& filename)
    : db_(db), cmd_(cmd), filename_(filename), running_(false) {
    // 以追加模式打开文件
    aof_file_.open(filename_, std::ios::out | std::ios::app);
    if (!aof_file_.is_open()) {
        std::cerr << "Failed to open AOF file: " << filename_ << std::endl;
    }
}

AofPersistence::~AofPersistence() {
    stopFsyncThread();
    if (aof_file_.is_open()) {
        fsync();
        aof_file_.close();
    }
}

void AofPersistence::appendCommand(const std::string& command) {
    std::lock_guard<std::mutex> lock(file_mutex_);
    if (aof_file_.is_open()) {
        aof_file_ << command;
        aof_file_.flush(); // 确保数据写入操作系统缓冲区
    }
}

void AofPersistence::loadFromAof() {
    std::ifstream file(filename_);
    if (!file.is_open()) {
        std::cout << "No AOF file found, starting fresh" << std::endl;
        return;
    }

    std::string line;
    int command_count = 0;
    while (std::getline(file, line)) {
        if (!line.empty()) {
            // 执行 AOF 中的命令
            cmd_.executeRedisProtocol(line);
            command_count++;
        }
    }

    std::cout << "Loaded " << command_count << " commands from AOF" << std::endl;
    file.close();
}

void AofPersistence::fsync() {
    std::lock_guard<std::mutex> lock(file_mutex_);
    if (aof_file_.is_open()) {
        aof_file_.flush();
        
#ifdef WINDOWS
        // Windows 平台使用 _commit
        // 获取 FILE* 指针
        FILE* file_ptr = nullptr;
        // 尝试获取底层的 FILE* 指针
        // 注意：这是一种不太标准的做法，但对于 MinGW 编译器有效
        file_ptr = fopen(filename_.c_str(), "r+");
        if (file_ptr != nullptr) {
            int fd = _fileno(file_ptr);
            if (fd != -1) {
                _commit(fd);
            }
            fclose(file_ptr);
        }
#else
        // Unix 平台使用 fsync
        int fd = fileno(aof_file_.rdbuf());
        if (fd != -1) {
            ::fsync(fd);
        }
#endif
    }
}

void AofPersistence::fsyncLoop() {
    while (running_) {
        // 每秒执行一次 fsync
        std::this_thread::sleep_for(std::chrono::seconds(1));
        fsync();
    }
}

void AofPersistence::startFsyncThread() {
    if (!running_) {
        running_ = true;
        fsync_thread_ = std::thread(&AofPersistence::fsyncLoop, this);
    }
}

void AofPersistence::stopFsyncThread() {
    if (running_) {
        running_ = false;
        if (fsync_thread_.joinable()) {
            fsync_thread_.join();
        }
    }
}
