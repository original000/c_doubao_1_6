#pragma once

#include "json.hpp"
#include <string>
#include <unordered_map>
#include <functional>
#include <mutex>
#include <thread>
#include <chrono>
#include <fstream>
#include <sys/stat.h>
#include <atomic>

class ConfigManager {
public:
    // 单例模式
    static ConfigManager& getInstance();
    
    // 禁止拷贝和移动
    ConfigManager(const ConfigManager&) = delete;
    ConfigManager& operator=(const ConfigManager&) = delete;
    ConfigManager(ConfigManager&&) = delete;
    ConfigManager& operator=(ConfigManager&&) = delete;
    
    // 初始化配置管理器
    bool initialize(const std::string& configDir = ".");
    
    // 获取配置根节点
    const json::Value& getRoot() const;
    
    // 类型安全的配置读取方法
    template <typename T>
    T get(const std::string& path, const T& defaultValue = T()) const;
    
    // 获取原始JSON值
    json::Value getRaw(const std::string& path) const;
    
    // 设置配置值
    template <typename T>
    void set(const std::string& path, const T& value);
    
    // 检查配置项是否存在
    bool has(const std::string& path) const;
    
    // 监听配置变化的回调函数类型
    using ConfigChangeListener = std::function<void(const std::string& changedKey)>;
    
    // 添加配置变化监听器
    void addChangeListener(const ConfigChangeListener& listener);
    void addChangeListener(std::function<void()> listener);
    
    // 移除配置变化监听器
    void removeChangeListener(std::function<void()> listener);
    
    // 移除所有配置变化监听器
    void removeAllChangeListeners();
    
    // 触发配置变化通知
    void notifyChangeListeners();
    
    // 启用文件监视（自动热加载）
    void enableFileWatch(bool enable = true, int intervalSeconds = 5);
    
    // 禁用文件监视
    void disableFileWatch();
    
    // 获取最后修改时间
    std::chrono::system_clock::time_point getLastModifiedTime() const;
    
    // 手动重新加载配置
    bool reload();
    
private:
    // 检查目录是否存在
    bool directoryExists(const std::string& path) const;
    
    // 加载配置文件（支持层级覆盖）
    bool loadConfig(const std::string& baseConfig = "default.json", const std::string& overrideConfig = "");
    
    // 析构函数
    ~ConfigManager();
    
private:
    ConfigManager();
    
    // 内部存储的配置数据
    json::Value rootConfig_;
    
    // 配置文件目录
    std::string configDir_;
    
    // 已加载的配置文件
    std::string currentBaseConfig_;
    std::string currentOverrideConfig_;
    
    // 文件最后修改时间
    std::unordered_map<std::string, std::chrono::system_clock::time_point> fileLastModified_;
    
    // 配置变化监听器列表
    std::vector<ConfigChangeListener> changeListeners_;
    
    // 线程同步锁
    mutable std::mutex mutex_;
    
    // 文件监视线程相关
    std::thread watchThread_;
    std::atomic<bool> watchEnabled_;
    int watchIntervalSeconds_;
    
    // 根据路径获取配置值
    json::Value getByPath(const std::string& path) const;
    
    // 从文件加载JSON
    bool loadJsonFromFile(const std::string& filePath, json::Value& outValue) const;
    
    // 保存文件最后修改时间
    void updateFileLastModified(const std::string& filePath);
    
    // 检查文件是否被修改
    bool isFileModified(const std::string& filePath) const;
    
    // 获取文件状态信息
    bool getFileStat(const std::string& filePath, struct stat& fileStat) const;
    
    // 合并配置（将source合并到target）
    void mergeConfig(json::Value& target, const json::Value& source);
    
    // 文件监视线程函数
    void watchThreadFunc();
    
    // 通知配置变化
    void notifyConfigChange(const std::string& changedKey);
};

// 模板特化实现

// int特化
template <>
inline int ConfigManager::get<int>(const std::string& path, const int& defaultValue) const {
    try {
        json::Value value = getByPath(path);
        if (value.isNumber()) {
            return value.asInt();
        }
    } catch (...) {
        // 忽略异常，返回默认值
    }
    return defaultValue;
}

// double特化
template <>
inline double ConfigManager::get<double>(const std::string& path, const double& defaultValue) const {
    try {
        json::Value value = getByPath(path);
        if (value.isNumber()) {
            return value.asNumber();
        }
    } catch (...) {
        // 忽略异常，返回默认值
    }
    return defaultValue;
}

// std::string特化
template <>
inline std::string ConfigManager::get<std::string>(const std::string& path, const std::string& defaultValue) const {
    try {
        json::Value value = getByPath(path);
        if (value.isString()) {
            return value.asString();
        }
    } catch (...) {
        // 忽略异常，返回默认值
    }
    return defaultValue;
}

// bool特化
template <>
inline bool ConfigManager::get<bool>(const std::string& path, const bool& defaultValue) const {
    try {
        json::Value value = getByPath(path);
        if (value.isBoolean()) {
            return value.asBool();
        }
    } catch (...) {
        // 忽略异常，返回默认值
    }
    return defaultValue;
}

// std::vector<int>特化
template <>
inline std::vector<int> ConfigManager::get<std::vector<int>>(const std::string& path, const std::vector<int>& defaultValue) const {
    try {
        json::Value value = getByPath(path);
        if (value.isArray()) {
            std::vector<int> result;
            for (size_t i = 0; i < value.size(); i++) {
                if (value[i].isNumber()) {
                    result.push_back(value[i].asInt());
                }
            }
            return result;
        }
    } catch (...) {
        // 忽略异常，返回默认值
    }
    return defaultValue;
}

// std::vector<double>特化
template <>
inline std::vector<double> ConfigManager::get<std::vector<double>>(const std::string& path, const std::vector<double>& defaultValue) const {
    try {
        json::Value value = getByPath(path);
        if (value.isArray()) {
            std::vector<double> result;
            for (size_t i = 0; i < value.size(); i++) {
                if (value[i].isNumber()) {
                    result.push_back(value[i].asNumber());
                }
            }
            return result;
        }
    } catch (...) {
        // 忽略异常，返回默认值
    }
    return defaultValue;
}

// std::vector<std::string>特化
template <>
inline std::vector<std::string> ConfigManager::get<std::vector<std::string>>(const std::string& path, const std::vector<std::string>& defaultValue) const {
    try {
        json::Value value = getByPath(path);
        if (value.isArray()) {
            std::vector<std::string> result;
            for (size_t i = 0; i < value.size(); i++) {
                if (value[i].isString()) {
                    result.push_back(value[i].asString());
                }
            }
            return result;
        }
    } catch (...) {
        // 忽略异常，返回默认值
    }
    return defaultValue;
}