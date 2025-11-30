#include "ConfigManager.h"
#include <iostream>
#include <thread>
#include <chrono>

// 配置变化监听器
void configChangeListener(const std::string& changedKey) {
    std::cout << "[配置变化通知] 键: " << changedKey << std::endl;
    
    // 读取并打印更新后的配置值
    auto& configManager = ConfigManager::getInstance();
    
    std::cout << "更新后的配置值：" << std::endl;
    std::cout << "- server.port: " << configManager.get<int>("server.port", 8080) << std::endl;
    std::cout << "- server.host: " << configManager.get<std::string>("server.host", "localhost") << std::endl;
    std::cout << "- server.debug: " << (configManager.get<bool>("server.debug", false) ? "true" : "false") << std::endl;
    std::cout << "- app.name: " << configManager.get<std::string>("app.name", "unknown") << std::endl;
    std::cout << "- app.version: " << configManager.get<double>("app.version", 1.0) << std::endl;
    
    // 打印数组配置
    auto features = configManager.get<std::vector<std::string>>("app.features", {});
    std::cout << "- app.features: [";
    for (size_t i = 0; i < features.size(); i++) {
        std::cout << "\"" << features[i] << "\"";
        if (i < features.size() - 1) std::cout << ", ";
    }
    std::cout << "]" << std::endl;
    
    std::cout << "----------------------------------------------------" << std::endl;
}

int main() {
    std::cout << "===== 配置中心演示程序 =====" << std::endl;
    
    return 0;
}