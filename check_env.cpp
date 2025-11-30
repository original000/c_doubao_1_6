#include <iostream>
#include <string>
#include <regex>

int main() {
    std::cout << "===== Environment Check =====" << std::endl;
    
    // 打印C++标准支持情况
    std::cout << "C++ Standard Support:" << std::endl;
    
#if __cplusplus >= 201703L
    std::cout << "  - C++17 is supported" << std::endl;
#elif __cplusplus >= 201402L
    std::cout << "  - C++14 is supported" << std::endl;
#elif __cplusplus >= 201103L
    std::cout << "  - C++11 is supported" << std::endl;
#else
    std::cout << "  - C++03 or earlier is supported" << std::endl;
#endif
    
    // 打印g++版本信息
    std::cout << "\ng++ Version:" << std::endl;
    std::cout << "  - " << __VERSION__ << std::endl;
    
    // 检查是否支持C++11特性，这是我们项目所需的最低标准
    #if __cplusplus >= 201103L
    std::cout << "\nConclusion: Environment is compatible for the logging system." << std::endl;
    return 0;
    #else
    std::cout << "\nConclusion: Environment may have issues. Please upgrade to support C++11." << std::endl;
    return 1;
    #endif
}