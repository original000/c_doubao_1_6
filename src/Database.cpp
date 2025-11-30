#include "Database.h"
#include <iostream>

Database::Database() {
    // 构造函数
}

Database::~Database() {
    // 析构函数
}

bool Database::set(const std::string& key, const Value& value, int expiry_seconds) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    DataWithExpiry data;
    data.value = value;
    
    if (expiry_seconds > 0) {
        data.has_expiry = true;
        data.expiry_time = std::chrono::steady_clock::now() + 
                           std::chrono::seconds(expiry_seconds);
    }
    
    data_[key] = data;
    return true;
}

bool Database::get(const std::string& key, Value& result) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    auto it = data_.find(key);
    if (it == data_.end()) {
        return false;
    }
    
    if (it->second.isExpired()) {
        data_.erase(it);
        return false;
    }
    
    result = it->second.value;
    return true;
}

bool Database::del(const std::string& key) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    auto it = data_.find(key);
    if (it == data_.end() || it->second.isExpired()) {
        return false;
    }
    
    data_.erase(it);
    return true;
}

bool Database::ensureHashType(const std::string& key) {
    auto it = data_.find(key);
    
    if (it == data_.end() || it->second.isExpired()) {
        // 创建新的 Hash 类型
        DataWithExpiry data;
        data.value.type = TYPE_HASH;
        data_[key] = data;
        return true;
    }
    
    // 检查类型是否匹配
    if (it->second.value.type != TYPE_HASH) {
        return false;
    }
    
    return true;
}

bool Database::hset(const std::string& key, const std::string& field, const std::string& value) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (!ensureHashType(key)) {
        return false;
    }
    
    data_[key].value.hash_value[field] = value;
    return true;
}

bool Database::hget(const std::string& key, const std::string& field, std::string& result) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    auto it = data_.find(key);
    if (it == data_.end() || it->second.isExpired()) {
        return false;
    }
    
    if (it->second.value.type != TYPE_HASH) {
        return false;
    }
    
    const auto& hash_map = it->second.value.hash_value;
    auto field_it = hash_map.find(field);
    if (field_it == hash_map.end()) {
        return false;
    }
    
    result = field_it->second;
    return true;
}

bool Database::ensureListType(const std::string& key) {
    auto it = data_.find(key);
    
    if (it == data_.end() || it->second.isExpired()) {
        // 创建新的 List 类型
        DataWithExpiry data;
        data.value.type = TYPE_LIST;
        data_[key] = data;
        return true;
    }
    
    // 检查类型是否匹配
    if (it->second.value.type != TYPE_LIST) {
        return false;
    }
    
    return true;
}

bool Database::lpush(const std::string& key, const std::string& value) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (!ensureListType(key)) {
        return false;
    }
    
    data_[key].value.list_value.insert(data_[key].value.list_value.begin(), value);
    return true;
}

bool Database::lrange(const std::string& key, int start, int stop, std::vector<std::string>& result) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    auto it = data_.find(key);
    if (it == data_.end() || it->second.isExpired()) {
        return false;
    }
    
    if (it->second.value.type != TYPE_LIST) {
        return false;
    }
    
    const auto& list = it->second.value.list_value;
    
    // 处理负索引
    int actual_start = (start < 0) ? static_cast<int>(list.size()) + start : start;
    int actual_stop = (stop < 0) ? static_cast<int>(list.size()) + stop : stop;
    
    // 边界检查
    actual_start = std::max(0, actual_start);
    actual_stop = std::min(static_cast<int>(list.size()) - 1, actual_stop);
    
    if (actual_start > actual_stop) {
        return true; // 空结果
    }
    
    // 复制结果
    result.assign(list.begin() + actual_start, list.begin() + actual_stop + 1);
    return true;
}

void Database::cleanupExpiredKeys() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    auto now = std::chrono::steady_clock::now();
    for (auto it = data_.begin(); it != data_.end();) {
        if (it->second.has_expiry && now > it->second.expiry_time) {
            it = data_.erase(it);
        } else {
            ++it;
        }
    }
}

std::vector<std::pair<std::string, DataWithExpiry>> Database::getAllKeyValues() const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    std::vector<std::pair<std::string, DataWithExpiry>> result;
    result.reserve(data_.size());
    
    for (auto it = data_.begin(); it != data_.end(); ++it) {
        const std::string& key = it->first;
        const DataWithExpiry& data = it->second;
        if (!data.isExpired()) {
            result.emplace_back(key, data);
        }
    }
    
    return result;
}

void Database::loadFromAof(const std::string& command) {
    // 这个函数将由 Command 类调用，解析 AOF 中的命令
    // 此处留空，实际实现将在 Command 类中完成
}
