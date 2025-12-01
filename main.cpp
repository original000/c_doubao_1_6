#include "IntegerCodec.h"
#include <iostream>
#include <random>
#include <algorithm>
#include <iomanip>

// 添加Windows平台的字符编码设置
#ifdef _WIN32
#include <windows.h>
#endif

void setupConsole() {
#ifdef _WIN32
    // 设置Windows控制台为UTF-8编码
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

int main() {
    // 设置控制台编码，确保中文正常显示
    setupConsole();
    
    std::cout << "整数压缩编码库测试程序" << std::endl;
    std::cout << "=======================" << std::endl;
    
    // 设置随机数生成器
    std::random_device rd;
    std::mt19937 gen(rd());
    
    // 测试不同类型的数据分布
    std::cout << "1. 生成1万个随机整数数据..." << std::endl;
    
    // 1. 测试均匀分布的随机整数
    std::vector<int32_t> randomData;
    randomData.reserve(10000);
    
    std::uniform_int_distribution<int32_t> dist(-2147483648, 2147483647); // 完整的int32范围
    for (int i = 0; i < 10000; ++i) {
        randomData.push_back(dist(gen));
    }
    
    std::cout << "   - 数据生成完成，总数：10,000个整数" << std::endl;
    std::cout << "   - 原始数据大小：" << randomData.size() * sizeof(int32_t) << " 字节" << std::endl;
    std::cout << std::endl;
    
    // 2. 测试小整数（0-1000）
    std::vector<int32_t> smallData;
    smallData.reserve(10000);
    std::uniform_int_distribution<int32_t> smallDist(0, 1000);
    for (int i = 0; i < 10000; ++i) {
        smallData.push_back(smallDist(gen));
    }
    
    // 3. 测试递增序列（适合Delta编码）
    std::vector<int32_t> sortedData;
    sortedData.reserve(10000);
    for (int i = 0; i < 10000; ++i) {
        sortedData.push_back(i * 10); // 均匀递增的序列
    }
    
    // 4. 测试混合数据（正负数都有）
    std::vector<int32_t> mixedData;
    mixedData.reserve(10000);
    std::uniform_int_distribution<int32_t> mixedDist(-1000000, 1000000);
    for (int i = 0; i < 10000; ++i) {
        mixedData.push_back(mixedDist(gen));
    }
    
    // 创建编码器实例
    IntegerCodec codec;
    
    std::cout << "2. 性能测试 - 均匀分布随机整数：" << std::endl;
    std::cout << "----------------------------------" << std::endl;
    codec.benchmark(randomData, &IntegerCodec::encodeVarint, &IntegerCodec::decodeVarint, "Varint编码");
    codec.benchmark(randomData, &IntegerCodec::encodeGroupVarint, &IntegerCodec::decodeGroupVarint, "Group Varint编码");
    codec.benchmark(randomData, &IntegerCodec::encodeDelta, &IntegerCodec::decodeDelta, "Delta编码");
    codec.benchmark(randomData, &IntegerCodec::encodeDeltaZigZagVarint, &IntegerCodec::decodeDeltaZigZagVarint, "Delta+ZigZag+Varint编码");
    
    std::cout << "3. 性能测试 - 小整数（0-1000）：" << std::endl;
    std::cout << "----------------------------------" << std::endl;
    codec.benchmark(smallData, &IntegerCodec::encodeVarint, &IntegerCodec::decodeVarint, "Varint编码");
    codec.benchmark(smallData, &IntegerCodec::encodeGroupVarint, &IntegerCodec::decodeGroupVarint, "Group Varint编码");
    codec.benchmark(smallData, &IntegerCodec::encodeDelta, &IntegerCodec::decodeDelta, "Delta编码");
    codec.benchmark(smallData, &IntegerCodec::encodeDeltaZigZagVarint, &IntegerCodec::decodeDeltaZigZagVarint, "Delta+ZigZag+Varint编码");
    
    std::cout << "4. 性能测试 - 递增序列数据：" << std::endl;
    std::cout << "----------------------------------" << std::endl;
    codec.benchmark(sortedData, &IntegerCodec::encodeVarint, &IntegerCodec::decodeVarint, "Varint编码");
    codec.benchmark(sortedData, &IntegerCodec::encodeGroupVarint, &IntegerCodec::decodeGroupVarint, "Group Varint编码");
    codec.benchmark(sortedData, &IntegerCodec::encodeDelta, &IntegerCodec::decodeDelta, "Delta编码");
    codec.benchmark(sortedData, &IntegerCodec::encodeDeltaZigZagVarint, &IntegerCodec::decodeDeltaZigZagVarint, "Delta+ZigZag+Varint编码");
    
    std::cout << "5. 性能测试 - 混合正负数数据：" << std::endl;
    std::cout << "----------------------------------" << std::endl;
    codec.benchmark(mixedData, &IntegerCodec::encodeVarint, &IntegerCodec::decodeVarint, "Varint编码");
    codec.benchmark(mixedData, &IntegerCodec::encodeGroupVarint, &IntegerCodec::decodeGroupVarint, "Group Varint编码");
    codec.benchmark(mixedData, &IntegerCodec::encodeDelta, &IntegerCodec::decodeDelta, "Delta编码");
    codec.benchmark(mixedData, &IntegerCodec::encodeDeltaZigZagVarint, &IntegerCodec::decodeDeltaZigZagVarint, "Delta+ZigZag+Varint编码");
    
    std::cout << "6. 最终比较 - 编码算法优缺点总结：" << std::endl;
    std::cout << "----------------------------------" << std::endl;
    std::cout << "Varint编码：" << std::endl;
    std::cout << "  - 优点：实现简单，对小整数压缩效果好" << std::endl;
    std::cout << "  - 缺点：对大整数压缩率低，每个整数最高需要5字节" << std::endl;
    
    std::cout << "Group Varint编码：" << std::endl;
    std::cout << "  - 优点：批量编码效率高，利用控制字节减少开销" << std::endl;
    std::cout << "  - 缺点：需要按4字节对齐，可能有填充开销" << std::endl;
    
    std::cout << "Delta编码：" << std::endl;
    std::cout << "  - 优点：对有序或接近有序的数据压缩效果极佳" << std::endl;
    std::cout << "  - 缺点：对随机数据效果较差" << std::endl;
    
    std::cout << "Delta+ZigZag+Varint编码：" << std::endl;
    std::cout << "  - 优点：综合利用多种技术，对混合数据和有序数据都有较好表现" << std::endl;
    std::cout << "  - 缺点：实现复杂度较高" << std::endl;
    
    std::cout << "\n测试完成！" << std::endl;
    
    return 0;
}