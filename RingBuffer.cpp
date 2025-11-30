#include "RingBuffer.h"

// 为RingBuffer类实现非内联方法
// 注意：由于RingBuffer是模板类，大多数实现已经在头文件中定义
// 这里可以添加一些辅助函数或特化实现

// 辅助函数：获取系统当前时间戳（纳秒）
std::chrono::nanoseconds get_current_timestamp() {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::steady_clock::now().time_since_epoch());
}

// 辅助函数：计算吞吐量（ops/sec）
double calculate_throughput(size_t operations, std::chrono::nanoseconds duration) {
    double seconds = duration.count() / 1e9;
    return operations / seconds;
}
