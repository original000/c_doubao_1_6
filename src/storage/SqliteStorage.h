#pragma once
#include <sqlite3.h>
#include <string>
#include <mutex>
#include <vector>
#include <memory>
#include "../model/ShortLink.h"
#include "../model/Stats.h"

namespace shortlink {

class SqliteStorage {
public:
    SqliteStorage(const std::string& db_path);
    ~SqliteStorage();
    
    // 初始化数据库
    bool init();
    
    // 短链接操作
    int64_t createShortLink(const ShortLink& link);
    std::shared_ptr<ShortLink> getShortLinkByCode(const std::string& code);
    std::shared_ptr<ShortLink> getShortLinkById(int64_t id);
    bool disableShortLink(int64_t id);
    
    // 访问日志操作
    bool recordAccessLog(const AccessLog& log);
    LinkStats getLinkStats(int64_t id);
    
    // 62进制ID生成
    std::string idToCode(int64_t id);
    int64_t codeToId(const std::string& code);
    
private:
    sqlite3* db_;
    std::string db_path_;
    std::mutex db_mutex_;
    
    // 预编译语句
    sqlite3_stmt* create_link_stmt_;
    sqlite3_stmt* get_link_by_code_stmt_;
    sqlite3_stmt* get_link_by_id_stmt_;
    sqlite3_stmt* disable_link_stmt_;
    sqlite3_stmt* record_access_stmt_;
    sqlite3_stmt* get_link_stats_stmt_;
    sqlite3_stmt* get_recent_logs_stmt_;
    sqlite3_stmt* get_total_accesses_stmt_;
    
    // 初始化预编译语句
    bool initPreparedStatements();
    void finalizePreparedStatements();
    
    // 执行事务
    bool executeTransaction(const std::function<bool()>& transaction_func);
};

} // namespace shortlink
