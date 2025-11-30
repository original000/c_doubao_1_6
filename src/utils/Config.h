#pragma once
#include <string>

namespace shortlink {

struct Config {
    std::string host = "0.0.0.0";
    int port = 8080;
    std::string db_path = "shortlink.db";
    int cache_capacity = 10000;
    int thread_pool_size = 16;
    std::string log_file = "shortlink.log";
};

class ConfigManager {
public:
    static ConfigManager& getInstance();
    
    void load(const std::string& config_file = "");
    const Config& getConfig() const;
    
private:
    ConfigManager();
    Config config_;
};

#define CONFIG ConfigManager::getInstance().getConfig()

} // namespace shortlink
