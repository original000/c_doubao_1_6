#include "AsyncLogger.h"
#include <iostream>
#include <thread>
#include <vector>
#include <chrono>
#include <atomic>

// 测试函数：每个线程写入一定数量的日志
void log_thread(int thread_id, int log_count) {
    for (int i = 0; i < log_count; ++i) {
        char log_buf[128];
        int len = snprintf(log_buf, sizeof(log_buf), "Thread %d, log message %d", thread_id, i);
        g_async_logger->append(log_buf, len, AsyncLogger::INFO);
    }
}

int main() {
    // 打印g++版本信息
    std::cout << "===== g++ Version Info =====" << std::endl;
    std::cout << "g++ version: " << __VERSION__ << std::endl;
    std::cout << "C++ Standard: C++11" << std::endl;
    std::cout << "===========================" << std::endl;
    
    // 创建异步日志器
    g_async_logger = new AsyncLogger("test_log", 10 * 1024 * 1024); // 10MB per file for test
    g_async_logger->start();
    
    std::cout << "Async Logger started." << std::endl;
    
    // 测试单线程日志
    std::cout << "Testing single thread log..." << std::endl;
    auto start_time = std::chrono::high_resolution_clock::now();
    
    for (int i = 0; i < 1000; ++i) {
        char log_buf[128];
        int len = snprintf(log_buf, sizeof(log_buf), "Single thread test log %d", i);
        g_async_logger->append(log_buf, len, AsyncLogger::INFO);
    }
    
    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
    std::cout << "Single thread test completed in " << duration.count() << "ms" << std::endl;
    
    // 测试多线程日志
    const int num_threads = 8;
    const int logs_per_thread = 10000;
    std::cout << "Testing " << num_threads << " threads, each writing " 
              << logs_per_thread << " logs..." << std::endl;
    
    std::vector<std::thread> threads;
    start_time = std::chrono::high_resolution_clock::now();
    
    for (int i = 0; i < num_threads; ++i) {
        threads.emplace_back(log_thread, i, logs_per_thread);
    }
    
    for (auto& t : threads) {
        t.join();
    }
    
    end_time = std::chrono::high_resolution_clock::now();
    duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
    int total_logs = num_threads * logs_per_thread;
    
    std::cout << "Multi-thread test completed in " << duration.count() << "ms" << std::endl;
    std::cout << "Total logs: " << total_logs << std::endl;
    if (duration.count() > 0) {
        std::cout << "Log throughput: " << (total_logs * 1000 / duration.count()) << " logs/sec" << std::endl;
    }
    
    // 等待日志全部写入
    std::cout << "Waiting for logs to be written..." << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(3));
    
    // 停止日志器
    g_async_logger->stop();
    delete g_async_logger;
    g_async_logger = nullptr;
    
    std::cout << "Async Logger stopped. Test completed." << std::endl;
    
    return 0;
}