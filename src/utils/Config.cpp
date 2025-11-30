#include "Config.h"
#include <fstream>
#include <sstream>

namespace shortlink {

ConfigManager::ConfigManager() {
    // 默认配置
    config_.host = "0.0.0.0";
    config_.port = 8080;
    config_.db_path = "shortlink.db";
    config_.cache_capacity = 10000;
    config_.thread_pool_size = 16;
    config_.log_file = "shortlink.log";
}

ConfigManager& ConfigManager::getInstance() {
    static ConfigManager instance;
    return instance;
}

void ConfigManager::load(const std::string& config_file) {
    // 目前使用默认配置
    // 可以扩展为从配置文件加载
    if (!config_file.empty()) {
        // TODO: 实现从配置文件加载
        // 这里可以使用 JSON 或其他格式的配置文件
    }
}

const Config& ConfigManager::getConfig() const {
    return config_;
}

} // namespace shortlink
