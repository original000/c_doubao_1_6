#ifndef DATABASE_H
#define DATABASE_H

#include <string>
#include <unordered_map>
#include <vector>
#include <mutex>
#include <chrono>

// 自定义数据类型枚举
enum DataType {
    TYPE_STRING,
    TYPE_HASH,
    TYPE_LIST
};

// 自定义变体类型
struct Value {
    DataType type;
    std::string string_value;
    std::unordered_map<std::string, std::string> hash_value;
    std::vector<std::string> list_value;

    // 构造函数
    Value() : type(TYPE_STRING) {}
    explicit Value(const std::string& str) : type(TYPE_STRING), string_value(str) {}
    explicit Value(const std::unordered_map<std::string, std::string>& hash) : type(TYPE_HASH), hash_value(hash) {}
    explicit Value(const std::vector<std::string>& list) : type(TYPE_LIST), list_value(list) {}
};


// 带过期时间的数据结构
struct DataWithExpiry {
    Value value;
    std::chrono::steady_clock::time_point expiry_time;
    bool has_expiry = false;

    // 检查是否已过期
    bool isExpired() const {
        if (!has_expiry) return false;
        return std::chrono::steady_clock::now() > expiry_time;
    }
};

class Database {
public:
    Database();
    ~Database();

    // 字符串操作
    bool set(const std::string& key, const Value& value, int expiry_seconds = 0);
    bool get(const std::string& key, Value& result);
    bool del(const std::string& key);

    // Hash 操作
    bool hset(const std::string& key, const std::string& field, const std::string& value);
    bool hget(const std::string& key, const std::string& field, std::string& result);

    // List 操作
    bool lpush(const std::string& key, const std::string& value);
    bool lrange(const std::string& key, int start, int stop, std::vector<std::string>& result);

    // 清除过期键
    void cleanupExpiredKeys();

    // 获取所有键值对（用于 AOF 持久化）
    std::vector<std::pair<std::string, DataWithExpiry>> getAllKeyValues() const;

    // 从 AOF 加载数据
    void loadFromAof(const std::string& command);

private:
    std::unordered_map<std::string, DataWithExpiry> data_;
    mutable std::mutex mutex_;

    // 验证并创建 Hash 类型
    bool ensureHashType(const std::string& key);
    // 验证并创建 List 类型
    bool ensureListType(const std::string& key);
};

#endif // DATABASE_H
