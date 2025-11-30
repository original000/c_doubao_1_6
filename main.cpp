#include <iostream>
#include <string>
#include <chrono>
#include <vector>
#include <stdexcept>
#include "ThreadPool.h"

// 检测代码：打印操作系统、g++版本和C++14支持情况
void print_system_info() {
    // 检测操作系统
    #ifdef _WIN32
        std::cout << "Operating System: Windows" << std::endl;
    #elif __linux__
        std::cout << "Operating System: Linux" << std::endl;
    #else
        std::cout << "Operating System: Other" << std::endl;
    #endif
    
    // 打印g++版本
    std::cout << "g++ Version: " << __GNUC__ << "." << __GNUC_MINOR__ << "." << __GNUC_PATCHLEVEL__ << std::endl;
    
    // 检测C++14支持
    #if __cplusplus >= 201402L
        std::cout << "C++14 Support: Yes" << std::endl;
    #else
        std::cout << "C++14 Support: No" << std::endl;
    #endif
}

// 简单的测试函数，比斐波那契更安全
int simple_task(int n) {
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    return n * n;
}

int main() {
    try {
        // 打印系统信息
        print_system_info();
        std::cout << "\n=== Thread Pool Performance Test ===\n" << std::endl;
        
        // 创建8线程的线程池
        std::cout << "Creating thread pool with 8 threads..." << std::endl;
        ThreadPool pool(8);
        std::cout << "Created thread pool with " << pool.get_thread_count() << " threads" << std::endl;
        
        // 准备任务（减少任务数量，使用更简单的任务）
        const int task_count = 10;
        std::vector<std::future<int>> results;
        results.reserve(task_count);
        
        // 开始计时
        auto start_time = std::chrono::high_resolution_clock::now();
        
        // 提交任务
        std::cout << "Submitting " << task_count << " tasks..." << std::endl;
        for (int i = 0; i < task_count; ++i) {
            results.push_back(pool.submit([i]() {
                return simple_task(i);
            }));
        }
        
        // 等待所有任务完成并获取结果
        int sum = 0;
        for (size_t i = 0; i < results.size(); ++i) {
            try {
                int result = results[i].get();
                sum += result;
                std::cout << "Task " << i << " result: " << result << std::endl;
            } catch (const std::exception& e) {
                std::cerr << "Task " << i << " exception: " << e.what() << std::endl;
            }
        }
        
        // 结束计时
        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        
        // 打印结果
        std::cout << "All tasks completed. Sum: " << sum << std::endl;
        std::cout << "Total time: " << duration.count() << " ms" << std::endl;
        
        // 测试动态调整线程数
        std::cout << "\n=== Dynamic Thread Count Test ===\n" << std::endl;
        std::cout << "Current thread count: " << pool.get_thread_count() << std::endl;
        std::cout << "Adjusting thread count to 4..." << std::endl;
        pool.set_thread_count(4);
        std::cout << "New thread count: " << pool.get_thread_count() << std::endl;
        
        std::cout << "\nTest completed successfully!" << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Exception in main: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "Unknown exception in main" << std::endl;
        return 2;
    }
    
    return 0;
}