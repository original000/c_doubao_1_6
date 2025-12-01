#include "MemLeakDetector.h"
#include <iostream>

int main() {
    std::cout << "Simple Memory Leak Test" << std::endl;
    
    // 创建一些简单的内存泄漏
    for (int i = 0; i < 10; i++) {
        new int[i + 1];
        new char[i + 2];
    }
    
    std::cout << "Generating leak report..." << std::endl;
    
    // 显式调用泄漏报告生成
    MemLeakDetector::getInstance().generateLeakReport();
    
    std::cout << "Test completed." << std::endl;
    
    return 0;
}