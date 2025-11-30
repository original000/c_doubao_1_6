#include "src/server/HttpServer.h"
#include "src/service/ShortenService.h"
#include "src/storage/SqliteStorage.h"
#include "src/utils/Logger.h"
#include "src/utils/Config.h"
#include <iostream>
#include <memory>
#include <signal.h>

std::shared_ptr<shortlink::HttpServer> g_server;

void handleSignal(int signal) {
    std::cout << "\nReceived signal " << signal << ", shutting down..." << std::endl;
    if (g_server) {
        g_server->stop();
    }
    exit(0);
}

int main() {
    try {
        // 初始化配置
        shortlink::ConfigManager::getInstance().load();
        
        // 初始化日志
        shortlink::Logger::getInstance();
        shortlink::LOG_INFO("Starting Short Link Service...");
        
        // 初始化存储
        auto storage = std::make_shared<shortlink::SqliteStorage>(shortlink::CONFIG.db_path);
        if (!storage->init()) {
            shortlink::LOG_ERROR("Failed to initialize database");
            return 1;
        }
        
        // 初始化服务
        auto service = std::make_shared<shortlink::ShortenService>(storage, shortlink::CONFIG.cache_capacity);
        
        // 初始化服务器
        g_server = std::make_shared<shortlink::HttpServer>(service, shortlink::CONFIG.port);
        
        // 设置信号处理
        signal(SIGINT, handleSignal);
        signal(SIGTERM, handleSignal);
        
        // 启动服务器
        if (!g_server->start()) {
            shortlink::LOG_ERROR("Failed to start server");
            return 1;
        }
        
        // 保持程序运行
        std::cout << "Server running. Press Ctrl+C to stop." << std::endl;
        while (true) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
