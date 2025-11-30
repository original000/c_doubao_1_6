#include "RingBuffer.h"
#include <iostream>
#include <thread>
#include <vector>
#include <atomic>
#include <cassert>
#include <iomanip>
#include <mutex>

// 测试配置
const size_t PRODUCER_COUNT = 8;       // 生产者线程数
const size_t TOTAL_OPERATIONS = 10000; // 总操作次数
const size_t BUFFER_CAPACITY = 1024;   // 缓冲区容量（2的幂）

int main() {
    // 打印g++版本信息
    std::cout << "g++ version: " << __VERSION__ << std::endl;
    std::cout << "C++ standard: C++14" << std::endl;
    
    // 创建环形缓冲区
    RingBuffer<int> buffer(BUFFER_CAPACITY);
    
    // 统计变量
    std::atomic<size_t> produced_count(0);
    std::atomic<size_t> consumed_count(0);
    std::vector<std::atomic<int>> counters(PRODUCER_COUNT);
    
    // 用于正确性验证的原子变量
    std::atomic<int> sum_produced(0);
    std::atomic<int> sum_consumed(0);
    
    // 记录开始时间
    auto start_time = std::chrono::steady_clock::now();
    
    // 启动消费者线程
    std::thread consumer([&]() {
        int value;
        size_t local_consumed = 0;
        int local_sum = 0;
        
        while (local_consumed < TOTAL_OPERATIONS) {
            if (buffer.try_pop(value)) {
                local_consumed++;
                local_sum += value;
            } else {
                // 短暂休眠避免CPU过度占用
                std::this_thread::sleep_for(std::chrono::microseconds(1));
            }
        }
        
        // 最后统一更新原子变量，避免频繁原子操作
        consumed_count = local_consumed;
        sum_consumed = local_sum;
    });
    
    // 启动生产者线程
    std::vector<std::thread> producers;
    size_t ops_per_producer = TOTAL_OPERATIONS / PRODUCER_COUNT;
    size_t remainder = TOTAL_OPERATIONS % PRODUCER_COUNT;
    
    for (size_t i = 0; i < PRODUCER_COUNT; i++) {
        producers.emplace_back([&, producer_id = i]() {
            size_t ops_to_produce = ops_per_producer + (producer_id < remainder ? 1 : 0);
            size_t local_produced = 0;
            int local_sum = 0;
            
            while (local_produced < ops_to_produce) {
                int value = producer_id * 1000 + static_cast<int>(local_produced);
                int retry_count = 0;
                bool pushed = false;
                
                // 增加重试机制
                while (retry_count < 1000) {
                    if (buffer.try_push(value)) {
                        local_produced++;
                        local_sum += value;
                        pushed = true;
                        break;
                    }
                    retry_count++;
                    // 指数退避
                    if (retry_count < 10) {
                        std::this_thread::yield();
                    } else {
                        std::this_thread::sleep_for(std::chrono::microseconds(1));
                    }
                }
                
                if (!pushed) {
                    std::cerr << "生产者" << producer_id << "推送失败，重试次数过多" << std::endl;
                }
            }
            
            // 最后统一更新原子变量
            produced_count += local_produced;
            sum_produced += local_sum;
        });
    }
    
    // 等待所有生产者完成
    for (auto& producer : producers) {
        producer.join();
    }
    
    // 等待消费者完成
    consumer.join();
    
    // 记录结束时间
    auto end_time = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::nanoseconds>(end_time - start_time);
    
    // 计算吞吐量
    double ops_per_second = static_cast<double>(TOTAL_OPERATIONS) * 1e9 / duration.count();
    
    // 打印结果
    std::cout << "\n===== Benchmark Results =====" << std::endl;
    std::cout << "Total Operations: " << TOTAL_OPERATIONS << std::endl;
    std::cout << "Producer Threads: " << PRODUCER_COUNT << std::endl;
    std::cout << "Consumer Threads: 1" << std::endl;
    std::cout << "Buffer Capacity: " << BUFFER_CAPACITY << std::endl;
    std::cout << "Produced Count: " << produced_count << std::endl;
    std::cout << "Consumed Count: " << consumed_count << std::endl;
    
    // 转换为合适的单位显示吞吐量
    std::string throughput_unit = "ops/sec";
    double throughput_value = ops_per_second;
    
    if (throughput_value >= 1e9) {
        throughput_value /= 1e9;
        throughput_unit = "billion ops/sec";
    } else if (throughput_value >= 1e6) {
        throughput_value /= 1e6;
        throughput_unit = "million ops/sec";
    } else if (throughput_value >= 1e3) {
        throughput_value /= 1e3;
        throughput_unit = "thousand ops/sec";
    }
    
    std::cout << "Throughput: " << std::fixed << std::setprecision(1) 
              << throughput_value << " " << throughput_unit << std::endl;
    
    // 验证正确性
    bool is_correct = (sum_produced == sum_consumed) && 
                     (produced_count == consumed_count) && 
                     (produced_count == TOTAL_OPERATIONS);
    
    std::cout << "\n===== Correctness Verification =====" << std::endl;
    std::cout << "Sum Produced: " << sum_produced << std::endl;
    std::cout << "Sum Consumed: " << sum_consumed << std::endl;
    std::cout << "Produced: " << produced_count << "/" << TOTAL_OPERATIONS << std::endl;
    std::cout << "Consumed: " << consumed_count << "/" << TOTAL_OPERATIONS << std::endl;
    std::cout << "Verification: " << (is_correct ? "PASSED" : "FAILED") << std::endl;
    
    if (is_correct) {
        std::cout << "\nTest completed successfully!" << std::endl;
        return 0;
    } else {
        std::cerr << "Error: Data inconsistency detected!" << std::endl;
        return 1;
    }
}
