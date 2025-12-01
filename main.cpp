#include "LockProfiler.h"
#include <iostream>
#include <vector>
#include <random>
#include <chrono>
#include <unordered_set>
#include <algorithm>

const int NUM_MUTEXES = 10;
const int NUM_THREADS = 4;
const int RUN_TIME_SECONDS = 5;

// 共享数据和互斥锁
std::vector<ProfiledMutex> mutexes(NUM_MUTEXES);
std::vector<int> sharedData(NUM_MUTEXES, 0);

// 随机数生成器
std::random_device rd;
std::mt19937 gen(rd());
std::uniform_int_distribution<> mutexDist(0, NUM_MUTEXES - 1);
std::uniform_int_distribution<> sleepDist(1, 10); // 1-10ms

// 工作线程函数
void workerThread(int threadId) {
    auto endTime = std::chrono::steady_clock::now() + std::chrono::seconds(RUN_TIME_SECONDS);
    
    while (std::chrono::steady_clock::now() < endTime) {
        // 随机选择多个互斥锁（模拟复杂的锁竞争）
        int lockCount = 1 + (rand() % 3); // 1-3个锁
        std::vector<int> lockIndices;
        
        // 收集不重复的锁索引
        std::unordered_set<int> selectedLocks;
        while (selectedLocks.size() < lockCount) {
            int idx = mutexDist(gen);
            if (selectedLocks.find(idx) == selectedLocks.end()) {
                selectedLocks.insert(idx);
                lockIndices.push_back(idx);
            }
        }
        
        // 按顺序加锁以避免死锁
        std::sort(lockIndices.begin(), lockIndices.end());
        
        // 获取所有锁
        std::vector<std::unique_lock<ProfiledMutex>> locks;
        for (int idx : lockIndices) {
            locks.emplace_back(mutexes[idx]);
        }
        
        // 模拟工作
        for (int idx : lockIndices) {
            sharedData[idx]++;
            // 模拟一些计算工作
            volatile int sum = 0;
            for (int i = 0; i < 1000; i++) {
                sum += i * i;
            }
        }
        
        // 随机休眠一小段时间，持有锁时也会休眠，增加竞争
        int sleepTime = sleepDist(gen);
        std::this_thread::sleep_for(std::chrono::milliseconds(sleepTime));
        
        // 锁会自动释放
    }
    
    std::cout << "Thread " << threadId << " finished" << std::endl;
}

int main() {
    std::cout << "Starting lock contention profiler demo..." << std::endl;
    
    // 启动分析器
    LockProfiler::getInstance()->start();
    
    // 创建并启动工作线程
    std::vector<std::thread> threads;
    for (int i = 0; i < NUM_THREADS; i++) {
        threads.emplace_back(workerThread, i);
    }
    
    // 等待所有线程完成
    for (auto& t : threads) {
        if (t.joinable()) {
            t.join();
        }
    }
    
    // 停止分析器并导出结果
    std::cout << "Stopping profiler and exporting results..." << std::endl;
    LockProfiler::getInstance()->stop();
    
    // 打印共享数据的最终状态（验证线程正常工作）
    std::cout << "\nFinal shared data values:" << std::endl;
    for (int i = 0; i < NUM_MUTEXES; i++) {
        std::cout << "Data[" << i << "] = " << sharedData[i] << std::endl;
    }
    
    std::cout << "\nDemo completed. Check flamegraph.json for visualization." << std::endl;
    
    return 0;
}