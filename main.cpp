#include <iostream>
#include "MemLeakDetector.h"

// 创建内存泄漏的函数 - 简化版
void createLeaks(int count) {
    std::cout << "Creating " << count << " memory leaks..." << std::endl;
    for (int i = 0; i < count; i++) {
        // 简单分配，不执行复杂操作
        int* leak = new int(42);
        // 不释放，制造泄漏
    }
}

// 主函数 - 极简版本
int main() {
    std::cout << "Memory Leak Detector Test" << std::endl;
    std::cout << "Creating memory leaks..." << std::endl;
    
    // 创建少量明确的内存泄漏
    createLeaks(3);
    
    // 显式生成泄漏报告
    std::cout << "Generating leak report..." << std::endl;
    MemLeakDetector::getInstance().generateLeakReport();
    
    std::cout << "Test completed. Check leak_report.txt for details." << std::endl;
    return 0;
}