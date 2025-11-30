#ifndef AOF_PERSISTENCE_H
#define AOF_PERSISTENCE_H

#include <string>
#include <fstream>
#include <mutex>
#include <thread>
#include "Database.h"
#include "Command.h"

class AofPersistence {
public:
    AofPersistence(Database& db, Command& cmd, const std::string& filename = "aof.appendonly");
    ~AofPersistence();

    // 写入命令到 AOF 文件
    void appendCommand(const std::string& command);

    // 从 AOF 文件加载数据
    void loadFromAof();

    // 手动执行 fsync
    void fsync();

    // 启动 fsync 线程
    void startFsyncThread();

    // 停止 fsync 线程
    void stopFsyncThread();

private:
    Database& db_;
    Command& cmd_;
    std::string filename_;
    std::ofstream aof_file_;
    std::mutex file_mutex_;
    std::thread fsync_thread_;
    bool running_;

    // fsync 线程函数
    void fsyncLoop();
};

#endif // AOF_PERSISTENCE_H
