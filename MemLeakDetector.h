#ifndef MEM_LEAK_DETECTOR_H
#define MEM_LEAK_DETECTOR_H

#include "StackTraceWin.h"
#include <unordered_map>
#include <mutex>
#include <fstream>
#include <atomic>
#include <vector>
#include <string>
#include <iostream>

// 内存分配记录结构
struct MemoryRecord {
    size_t size;         // 分配的大小
    StackTraceWin trace; // 调用栈
    bool is_array;       // 是否是数组分配
    bool is_deleted;     // 是否已释放
};

class MemLeakDetector {
public:
    // 单例模式
    static MemLeakDetector& getInstance() {
        static MemLeakDetector instance;
        return instance;
    }
    
    // 记录内存分配 - 简化版，移除忽略列表检查
    void recordAllocation(void* ptr, size_t size, bool is_array) {
        std::lock_guard<std::mutex> lock(mutex_);
        
        // 创建调用栈但跳过前3帧
        StackTraceWin trace(3);
        
        records_[ptr] = MemoryRecord{
            size,
            trace,
            is_array,
            false
        };
        total_allocated_ += size;
    }
    
    // 记录内存释放 - 简化错误检测，只保留基本功能
    bool recordDeallocation(void* ptr, bool is_array) {
        std::lock_guard<std::mutex> lock(mutex_);
        
        auto it = records_.find(ptr);
        if (it == records_.end()) {
            // 无效指针，返回false
            return false;
        }
        
        // 检测double-free
        if (it->second.is_deleted) {
            return false;
        }
        
        // 记录释放状态
        it->second.is_deleted = true;
        total_allocated_ -= it->second.size;
        return true;
    }
    
    // 生成泄漏报告（公共方法，可手动调用）- 简化版本，不进行分组和排序
    void generateLeakReport() {
        std::lock_guard<std::mutex> lock(mutex_);
        
        std::ofstream report("leak_report.txt");
        if (!report.is_open()) {
            std::cerr << "Failed to open leak_report.txt for writing" << std::endl;
            return;
        }
        
        // 统计泄漏信息 - 简化统计逻辑
        size_t total_leaks = 0;
        size_t leak_size = 0;
        
        for (const auto& pair : records_) {
            if (!pair.second.is_deleted) {
                total_leaks++;
                leak_size += pair.second.size;
            }
        }
        
        // 写入报告头部
        report << "Memory Leak Report" << std::endl;
        report << "==================" << std::endl;
        report << "Total leaked blocks: " << total_leaks << std::endl;
        report << "Total leaked bytes: " << leak_size << std::endl;
        report << "==================" << std::endl << std::endl;
        
        // 直接列出所有未释放的内存块，不进行排序
        report << "Unreleased memory blocks:" << std::endl;
        report << "------------------------" << std::endl;
        
        for (const auto& pair : records_) {
            if (!pair.second.is_deleted) {
                report << "Address: " << pair.first << ", Size: " << pair.second.size << " bytes" << std::endl;
                report << "Call stack:" << std::endl;
                report << pair.second.trace.toString() << std::endl;
                report << "------------------------" << std::endl;
            }
        }
        
        report.close();
        std::cout << "Leak report generated: leak_report.txt" << std::endl;
    }
    
private:
    MemLeakDetector() = default;
    // 移除析构函数中的自动报告生成，避免程序退出时的潜在问题
    ~MemLeakDetector() {}
    
    std::unordered_map<void*, MemoryRecord> records_; // 内存记录
    std::mutex mutex_;                               // 互斥锁保护并发访问
    std::atomic<size_t> total_allocated_ = {0};      // 当前已分配内存总量
};

// 全局new操作符重载
void* operator new(size_t size) {
    void* ptr = malloc(size);
    if (ptr) {
        MemLeakDetector::getInstance().recordAllocation(ptr, size, false);
    }
    return ptr;
}

// 全局delete操作符重载
void operator delete(void* ptr) noexcept {
    if (ptr) {
        if (MemLeakDetector::getInstance().recordDeallocation(ptr, false)) {
            free(ptr);
        }
    }
}

// 全局new[]操作符重载
void* operator new[](size_t size) {
    void* ptr = malloc(size);
    if (ptr) {
        MemLeakDetector::getInstance().recordAllocation(ptr, size, true);
    }
    return ptr;
}

// 全局delete[]操作符重载
void operator delete[](void* ptr) noexcept {
    if (ptr) {
        if (MemLeakDetector::getInstance().recordDeallocation(ptr, true)) {
            free(ptr);
        }
    }
}

#endif // MEM_LEAK_DETECTOR_H