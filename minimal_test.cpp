#include <iostream>
#include <fstream>
#include <windows.h>

// 极简版内存泄漏检测器
class MinimalLeakDetector {
private:
    // 将私有成员移到前面，确保正确访问
    std::map<void*, size_t> allocs;  // 简单的指针到大小的映射
    size_t totalAllocated = 0;

    MinimalLeakDetector() {}
    ~MinimalLeakDetector() {}

public:
    static MinimalLeakDetector& getInstance() {
        static MinimalLeakDetector instance;
        return instance;
    }

    // 记录分配
    void recordAlloc(void* ptr, size_t size) {
        allocs[ptr] = size;
        totalAllocated += size;
    }

    // 记录释放
    void recordDealloc(void* ptr) {
        auto it = allocs.find(ptr);
        if (it != allocs.end()) {
            allocs.erase(it);
        }
    }

    // 生成报告
    void generateReport(const char* filename) {
        std::ofstream report(filename);
        if (!report.is_open()) {
            std::cout << "无法创建报告文件: " << filename << std::endl;
            return;
        }

        report << "=== 简易内存泄漏报告 ===\n";
        report << "检测到的泄漏数量: " << allocs.size() << "\n";
        
        size_t leakSize = 0;
        for (const auto& pair : allocs) {
            leakSize += pair.second;
        }
        report << "泄漏的字节数: " << leakSize << "\n";
        
        report << "\n泄漏详情:\n";
        int count = 1;
        for (const auto& pair : allocs) {
            report << "#" << count++ << " 地址: " << pair.first 
                   << ", 大小: " << pair.second << " 字节\n";
        }
        
        report.close();
        std::cout << "报告已生成: " << filename << std::endl;
    }
};

// 重定义new和delete
void* operator new(size_t size) {
    void* ptr = malloc(size);
    MinimalLeakDetector::getInstance().recordAlloc(ptr, size);
    return ptr;
}

void operator delete(void* ptr) noexcept {
    if (ptr) {
        MinimalLeakDetector::getInstance().recordDealloc(ptr);
        free(ptr);
    }
}

int main() {
    std::cout << "运行极简内存泄漏检测测试..." << std::endl;
    
    // 创建一些内存泄漏
    int* p1 = new int(42);
    char* p2 = new char[100];
    float* p3 = new float(3.14f);
    
    // 只释放一个，留下两个泄漏
    delete p1;
    
    // 生成报告到当前目录
    MinimalLeakDetector::getInstance().generateReport("minimal_leak_report.txt");
    
    std::cout << "测试完成，请检查minimal_leak_report.txt文件" << std::endl;
    return 0;
}