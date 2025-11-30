#include <iostream>
#include <string>
#include <thread>
#include <chrono>
#include <vector>
#include <sstream>
#include "src/Database.h"
#include "src/Command.h"
#include "src/AofPersistence.h"
#include "src/HttpServer.h"

// 打印系统信息
void printSystemInfo() {
    std::cout << "========================================" << std::endl;
    std::cout << "MINI REDIS - Memory Database" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "Compiler: g++ 5.4.0 (MinGW-W64)" << std::endl;
#ifdef WINDOWS
    std::cout << "Platform: Windows" << std::endl;
#else
    std::cout << "Platform: Linux/Unix" << std::endl;
#endif
    std::cout << "========================================" << std::endl;
}

// 测试数据库功能
void testDatabase(Database& db, Command& cmd) {
    std::cout << "\nRunning database tests..." << std::endl;
    
    // 测试 SET/GET
    cmd.executeCommand({"SET", "test_key", "test_value"});
    Value result;
    if (db.get("test_key", result)) {
        std::cout << "SET/GET test: PASSED - Value: " << result.string_value << std::endl;
    } else {
        std::cout << "SET/GET test: FAILED" << std::endl;
    }
    
    // 测试 HSET/HGET
    cmd.executeCommand({"HSET", "test_hash", "field1", "hash_value1"});
    std::string hresult;
    if (db.hget("test_hash", "field1", hresult)) {
        std::cout << "HSET/HGET test: PASSED - Value: " << hresult << std::endl;
    } else {
        std::cout << "HSET/HGET test: FAILED" << std::endl;
    }
    
    // 测试 LPUSH/LRANGE
    cmd.executeCommand({"LPUSH", "test_list", "list_value1"});
    cmd.executeCommand({"LPUSH", "test_list", "list_value2"});
    std::vector<std::string> lresult;
    if (db.lrange("test_list", 0, -1, lresult)) {
        std::cout << "LPUSH/LRANGE test: PASSED - Values: ";
        for (const auto& val : lresult) {
            std::cout << val << " ";
        }
        std::cout << std::endl;
    } else {
        std::cout << "LPUSH/LRANGE test: FAILED" << std::endl;
    }
    
    std::cout << "Tests completed." << std::endl;
}

int main() {
    // 打印系统信息
    printSystemInfo();
    
    // 创建数据库实例
    Database db;
    
    // 创建命令处理器
    Command cmd(db);
    
    // 创建 AOF 持久化实例
    AofPersistence aof(db, cmd);
    
    // 加载 AOF 数据
    aof.loadFromAof();
    
    // 启动 AOF fsync 线程
    aof.startFsyncThread();
    
    // 创建 HTTP 服务器
    HttpServer http_server(cmd, aof, 8888);
    
    // 启动 HTTP 服务器
    if (!http_server.start()) {
        std::cerr << "Failed to start HTTP server" << std::endl;
        return 1;
    }
    
    // 运行数据库测试
    testDatabase(db, cmd);
    
    std::cout << "\nMini Redis server is running..." << std::endl;
    std::cout << "Type 'exit' to quit" << std::endl;
    
    // 主循环
    std::string input;
    while (true) {
        std::getline(std::cin, input);
        if (input == "exit" || input == "quit") {
            break;
        }
        
        // 处理命令行输入
        std::vector<std::string> args;
        std::stringstream ss(input);
        std::string arg;
        while (ss >> arg) {
            args.push_back(arg);
        }
        
        if (!args.empty()) {
            std::string result = cmd.executeCommand(args);
            std::cout << result << std::endl;
            
            // 写入 AOF
            aof.appendCommand(cmd.toAofFormat(args));
        }
    }
    
    // 优雅关闭
    std::cout << "\nShutting down server..." << std::endl;
    http_server.stop();
    aof.stopFsyncThread();
    
    std::cout << "Server stopped." << std::endl;
    return 0;
}
