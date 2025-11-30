#include "SqliteStorage.h"
#include "../utils/Logger.h"
#include <sstream>
#include <chrono>

namespace shortlink {

const std::string BASE62_CHARS = "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";

SqliteStorage::SqliteStorage(const std::string& db_path)
    : db_(nullptr), db_path_(db_path),
      create_link_stmt_(nullptr),
      get_link_by_code_stmt_(nullptr),
      get_link_by_id_stmt_(nullptr),
      disable_link_stmt_(nullptr),
      record_access_stmt_(nullptr),
      get_link_stats_stmt_(nullptr),
      get_recent_logs_stmt_(nullptr),
      get_total_accesses_stmt_(nullptr) {
}

SqliteStorage::~SqliteStorage() {
    finalizePreparedStatements();
    if (db_) {
        sqlite3_close(db_);
        db_ = nullptr;
    }
}

bool SqliteStorage::init() {
    std::lock_guard<std::mutex> lock(db_mutex_);
    
    // 打开数据库
    if (sqlite3_open(db_path_.c_str(), &db_) != SQLITE_OK) {
        LOG_ERROR("Failed to open database: " + std::string(sqlite3_errmsg(db_)));
        return false;
    }
    
    // 创建表
    const char* create_links_table = R"(
        CREATE TABLE IF NOT EXISTS links (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            short_code TEXT NOT NULL UNIQUE,
            long_url TEXT NOT NULL,
            custom_alias TEXT UNIQUE,
            created_at INTEGER NOT NULL,
            expire_at INTEGER NOT NULL,
            disabled INTEGER DEFAULT 0
        );
    )";
    
    const char* create_logs_table = R"(
        CREATE TABLE IF NOT EXISTS access_logs (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            link_id INTEGER NOT NULL,
            ip TEXT NOT NULL,
            user_agent TEXT NOT NULL,
            accessed_at INTEGER NOT NULL,
            FOREIGN KEY (link_id) REFERENCES links(id)
        );
    )";
    
    const char* create_indexes = R"(
        CREATE INDEX IF NOT EXISTS idx_links_short_code ON links(short_code);
        CREATE INDEX IF NOT EXISTS idx_links_custom_alias ON links(custom_alias);
        CREATE INDEX IF NOT EXISTS idx_access_logs_link_id ON access_logs(link_id);
    )";
    
    char* err_msg = nullptr;
    if (sqlite3_exec(db_, create_links_table, nullptr, nullptr, &err_msg) != SQLITE_OK) {
        LOG_ERROR("Failed to create links table: " + std::string(err_msg));
        sqlite3_free(err_msg);
        return false;
    }
    
    if (sqlite3_exec(db_, create_logs_table, nullptr, nullptr, &err_msg) != SQLITE_OK) {
        LOG_ERROR("Failed to create access_logs table: " + std::string(err_msg));
        sqlite3_free(err_msg);
        return false;
    }
    
    if (sqlite3_exec(db_, create_indexes, nullptr, nullptr, &err_msg) != SQLITE_OK) {
        LOG_ERROR("Failed to create indexes: " + std::string(err_msg));
        sqlite3_free(err_msg);
        return false;
    }
    
    // 初始化预编译语句
    return initPreparedStatements();
}

bool SqliteStorage::initPreparedStatements() {
    // create_link_stmt_
    const char* create_link_sql = R"(
        INSERT INTO links (short_code, long_url, custom_alias, created_at, expire_at, disabled)
        VALUES (?, ?, ?, ?, ?, ?)
    )";
    if (sqlite3_prepare_v2(db_, create_link_sql, -1, &create_link_stmt_, nullptr) != SQLITE_OK) {
        LOG_ERROR("Failed to prepare create_link_stmt_");
        return false;
    }
    
    // get_link_by_code_stmt_
    const char* get_by_code_sql = R"(
        SELECT id, short_code, long_url, custom_alias, created_at, expire_at, disabled
        FROM links WHERE short_code = ? OR custom_alias = ?
    )";
    if (sqlite3_prepare_v2(db_, get_by_code_sql, -1, &get_link_by_code_stmt_, nullptr) != SQLITE_OK) {
        LOG_ERROR("Failed to prepare get_link_by_code_stmt_");
        return false;
    }
    
    // get_link_by_id_stmt_
    const char* get_by_id_sql = R"(
        SELECT id, short_code, long_url, custom_alias, created_at, expire_at, disabled
        FROM links WHERE id = ?
    )";
    if (sqlite3_prepare_v2(db_, get_by_id_sql, -1, &get_link_by_id_stmt_, nullptr) != SQLITE_OK) {
        LOG_ERROR("Failed to prepare get_link_by_id_stmt_");
        return false;
    }
    
    // disable_link_stmt_
    const char* disable_sql = R"(
        UPDATE links SET disabled = 1 WHERE id = ?
    )";
    if (sqlite3_prepare_v2(db_, disable_sql, -1, &disable_link_stmt_, nullptr) != SQLITE_OK) {
        LOG_ERROR("Failed to prepare disable_link_stmt_");
        return false;
    }
    
    // record_access_stmt_
    const char* record_access_sql = R"(
        INSERT INTO access_logs (link_id, ip, user_agent, accessed_at) VALUES (?, ?, ?, ?)
    )";
    if (sqlite3_prepare_v2(db_, record_access_sql, -1, &record_access_stmt_, nullptr) != SQLITE_OK) {
        LOG_ERROR("Failed to prepare record_access_stmt_");
        return false;
    }
    
    // get_total_accesses_stmt_
    const char* total_accesses_sql = R"(
        SELECT COUNT(*) FROM access_logs WHERE link_id = ?
    )";
    if (sqlite3_prepare_v2(db_, total_accesses_sql, -1, &get_total_accesses_stmt_, nullptr) != SQLITE_OK) {
        LOG_ERROR("Failed to prepare get_total_accesses_stmt_");
        return false;
    }
    
    // get_recent_logs_stmt_
    const char* recent_logs_sql = R"(
        SELECT link_id, ip, user_agent, accessed_at
        FROM access_logs WHERE link_id = ? ORDER BY accessed_at DESC LIMIT 20
    )";
    if (sqlite3_prepare_v2(db_, recent_logs_sql, -1, &get_recent_logs_stmt_, nullptr) != SQLITE_OK) {
        LOG_ERROR("Failed to prepare get_recent_logs_stmt_");
        return false;
    }
    
    return true;
}

void SqliteStorage::finalizePreparedStatements() {
    if (create_link_stmt_) { sqlite3_finalize(create_link_stmt_); create_link_stmt_ = nullptr; }
    if (get_link_by_code_stmt_) { sqlite3_finalize(get_link_by_code_stmt_); get_link_by_code_stmt_ = nullptr; }
    if (get_link_by_id_stmt_) { sqlite3_finalize(get_link_by_id_stmt_); get_link_by_id_stmt_ = nullptr; }
    if (disable_link_stmt_) { sqlite3_finalize(disable_link_stmt_); disable_link_stmt_ = nullptr; }
    if (record_access_stmt_) { sqlite3_finalize(record_access_stmt_); record_access_stmt_ = nullptr; }
    if (get_total_accesses_stmt_) { sqlite3_finalize(get_total_accesses_stmt_); get_total_accesses_stmt_ = nullptr; }
    if (get_recent_logs_stmt_) { sqlite3_finalize(get_recent_logs_stmt_); get_recent_logs_stmt_ = nullptr; }
}

int64_t SqliteStorage::createShortLink(const ShortLink& link) {
    std::lock_guard<std::mutex> lock(db_mutex_);
    
    sqlite3_reset(create_link_stmt_);
    
    sqlite3_bind_text(create_link_stmt_, 1, link.short_code.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(create_link_stmt_, 2, link.long_url.c_str(), -1, SQLITE_TRANSIENT);
    
    if (link.custom_alias.empty()) {
        sqlite3_bind_null(create_link_stmt_, 3);
    } else {
        sqlite3_bind_text(create_link_stmt_, 3, link.custom_alias.c_str(), -1, SQLITE_TRANSIENT);
    }
    
    auto created_at_ts = std::chrono::duration_cast<std::chrono::seconds>(
        link.created_at.time_since_epoch()).count();
    auto expire_at_ts = std::chrono::duration_cast<std::chrono::seconds>(
        link.expire_at.time_since_epoch()).count();
    
    sqlite3_bind_int64(create_link_stmt_, 4, created_at_ts);
    sqlite3_bind_int64(create_link_stmt_, 5, expire_at_ts);
    sqlite3_bind_int(create_link_stmt_, 6, link.disabled ? 1 : 0);
    
    if (sqlite3_step(create_link_stmt_) != SQLITE_DONE) {
        LOG_ERROR("Failed to create short link: " + std::string(sqlite3_errmsg(db_)));
        return -1;
    }
    
    return sqlite3_last_insert_rowid(db_);
}

std::shared_ptr<ShortLink> SqliteStorage::getShortLinkByCode(const std::string& code) {
    std::lock_guard<std::mutex> lock(db_mutex_);
    
    sqlite3_reset(get_link_by_code_stmt_);
    sqlite3_bind_text(get_link_by_code_stmt_, 1, code.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(get_link_by_code_stmt_, 2, code.c_str(), -1, SQLITE_TRANSIENT);
    
    if (sqlite3_step(get_link_by_code_stmt_) != SQLITE_ROW) {
        return nullptr;
    }
    
    auto link = std::make_shared<ShortLink>();
    link->id = sqlite3_column_int64(get_link_by_code_stmt_, 0);
    link->short_code = reinterpret_cast<const char*>(sqlite3_column_text(get_link_by_code_stmt_, 1));
    link->long_url = reinterpret_cast<const char*>(sqlite3_column_text(get_link_by_code_stmt_, 2));
    
    if (sqlite3_column_type(get_link_by_code_stmt_, 3) != SQLITE_NULL) {
        link->custom_alias = reinterpret_cast<const char*>(sqlite3_column_text(get_link_by_code_stmt_, 3));
    }
    
    auto created_at_ts = sqlite3_column_int64(get_link_by_code_stmt_, 4);
    auto expire_at_ts = sqlite3_column_int64(get_link_by_code_stmt_, 5);
    
    link->created_at = std::chrono::system_clock::time_point(
        std::chrono::seconds(created_at_ts));
    link->expire_at = std::chrono::system_clock::time_point(
        std::chrono::seconds(expire_at_ts));
    
    link->disabled = sqlite3_column_int(get_link_by_code_stmt_, 6) != 0;
    
    return link;
}

std::shared_ptr<ShortLink> SqliteStorage::getShortLinkById(int64_t id) {
    std::lock_guard<std::mutex> lock(db_mutex_);
    
    sqlite3_reset(get_link_by_id_stmt_);
    sqlite3_bind_int64(get_link_by_id_stmt_, 1, id);
    
    if (sqlite3_step(get_link_by_id_stmt_) != SQLITE_ROW) {
        return nullptr;
    }
    
    auto link = std::make_shared<ShortLink>();
    link->id = sqlite3_column_int64(get_link_by_id_stmt_, 0);
    link->short_code = reinterpret_cast<const char*>(sqlite3_column_text(get_link_by_id_stmt_, 1));
    link->long_url = reinterpret_cast<const char*>(sqlite3_column_text(get_link_by_id_stmt_, 2));
    
    if (sqlite3_column_type(get_link_by_id_stmt_, 3) != SQLITE_NULL) {
        link->custom_alias = reinterpret_cast<const char*>(sqlite3_column_text(get_link_by_id_stmt_, 3));
    }
    
    auto created_at_ts = sqlite3_column_int64(get_link_by_id_stmt_, 4);
    auto expire_at_ts = sqlite3_column_int64(get_link_by_id_stmt_, 5);
    
    link->created_at = std::chrono::system_clock::time_point(
        std::chrono::seconds(created_at_ts));
    link->expire_at = std::chrono::system_clock::time_point(
        std::chrono::seconds(expire_at_ts));
    
    link->disabled = sqlite3_column_int(get_link_by_id_stmt_, 6) != 0;
    
    return link;
}

bool SqliteStorage::disableShortLink(int64_t id) {
    std::lock_guard<std::mutex> lock(db_mutex_);
    
    sqlite3_reset(disable_link_stmt_);
    sqlite3_bind_int64(disable_link_stmt_, 1, id);
    
    if (sqlite3_step(disable_link_stmt_) != SQLITE_DONE) {
        LOG_ERROR("Failed to disable short link: " + std::string(sqlite3_errmsg(db_)));
        return false;
    }
    
    return sqlite3_changes(db_) > 0;
}

bool SqliteStorage::recordAccessLog(const AccessLog& log) {
    std::lock_guard<std::mutex> lock(db_mutex_);
    
    sqlite3_reset(record_access_stmt_);
    sqlite3_bind_int64(record_access_stmt_, 1, log.link_id);
    sqlite3_bind_text(record_access_stmt_, 2, log.ip.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(record_access_stmt_, 3, log.user_agent.c_str(), -1, SQLITE_TRANSIENT);
    
    auto accessed_at_ts = std::chrono::duration_cast<std::chrono::seconds>(
        log.accessed_at.time_since_epoch()).count();
    sqlite3_bind_int64(record_access_stmt_, 4, accessed_at_ts);
    
    if (sqlite3_step(record_access_stmt_) != SQLITE_DONE) {
        LOG_ERROR("Failed to record access log: " + std::string(sqlite3_errmsg(db_)));
        return false;
    }
    
    return true;
}

LinkStats SqliteStorage::getLinkStats(int64_t id) {
    LinkStats stats;
    
    // 获取链接信息
    auto link = getShortLinkById(id);
    if (!link) {
        return stats;
    }
    
    stats.id = link->id;
    stats.short_code = link->short_code;
    stats.long_url = link->long_url;
    stats.custom_alias = link->custom_alias;
    stats.created_at = link->created_at;
    stats.expire_at = link->expire_at;
    stats.disabled = link->disabled;
    
    // 获取总访问次数
    {
        std::lock_guard<std::mutex> lock(db_mutex_);
        sqlite3_reset(get_total_accesses_stmt_);
        sqlite3_bind_int64(get_total_accesses_stmt_, 1, id);
        
        if (sqlite3_step(get_total_accesses_stmt_) == SQLITE_ROW) {
            stats.total_accesses = sqlite3_column_int(get_total_accesses_stmt_, 0);
        }
    }
    
    // 获取最近20条访问记录
    {
        std::lock_guard<std::mutex> lock(db_mutex_);
        sqlite3_reset(get_recent_logs_stmt_);
        sqlite3_bind_int64(get_recent_logs_stmt_, 1, id);
        
        while (sqlite3_step(get_recent_logs_stmt_) == SQLITE_ROW) {
            AccessLog log;
            log.link_id = sqlite3_column_int64(get_recent_logs_stmt_, 0);
            log.ip = reinterpret_cast<const char*>(sqlite3_column_text(get_recent_logs_stmt_, 1));
            log.user_agent = reinterpret_cast<const char*>(sqlite3_column_text(get_recent_logs_stmt_, 2));
            
            auto accessed_at_ts = sqlite3_column_int64(get_recent_logs_stmt_, 3);
            log.accessed_at = std::chrono::system_clock::time_point(
                std::chrono::seconds(accessed_at_ts));
            
            stats.recent_logs.push_back(log);
        }
    }
    
    return stats;
}

std::string SqliteStorage::idToCode(int64_t id) {
    std::string code;
    while (id > 0) {
        code = BASE62_CHARS[id % 62] + code;
        id /= 62;
    }
    return code.empty() ? "0" : code;
}

int64_t SqliteStorage::codeToId(const std::string& code) {
    int64_t id = 0;
    for (char c : code) {
        id = id * 62;
        if (c >= '0' && c <= '9') {
            id += c - '0';
        } else if (c >= 'a' && c <= 'z') {
            id += c - 'a' + 10;
        } else if (c >= 'A' && c <= 'Z') {
            id += c - 'A' + 36;
        }
    }
    return id;
}

bool SqliteStorage::executeTransaction(const std::function<bool()>& transaction_func) {
    std::lock_guard<std::mutex> lock(db_mutex_);
    
    if (sqlite3_exec(db_, "BEGIN TRANSACTION", nullptr, nullptr, nullptr) != SQLITE_OK) {
        return false;
    }
    
    bool success = transaction_func();
    
    if (success) {
        success = (sqlite3_exec(db_, "COMMIT", nullptr, nullptr, nullptr) == SQLITE_OK);
    } else {
        sqlite3_exec(db_, "ROLLBACK", nullptr, nullptr, nullptr);
    }
    
    return success;
}

} // namespace shortlink
