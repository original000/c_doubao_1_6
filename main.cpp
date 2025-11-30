#include "Coroutine.h"
#include <iostream>
#include <vector>
#include <chrono>
#include <mutex>
#include <condition_variable>

// 生产者消费者共享数据
struct SharedData {
    std::mutex mutex;
    std::condition_variable cv;
    int buffer;         // 简单的单元素缓冲区
    bool has_data;      // 缓冲区是否有数据
    int produced_count; // 已生产的总数
    int consumed_count; // 已消费的总数
    const int MAX_COUNT; // 最大生产消费次数
    
    SharedData(int max_count) : has_data(false), produced_count(0), consumed_count(0), MAX_COUNT(max_count) {}
};

// 生产者协程函数
void producer(SharedData& data, int producer_id, int iterations) {
    for (int i = 0; i < iterations; ++i) {
        {   
            std::unique_lock<std::mutex> lock(data.mutex);
            // 等待缓冲区为空
            while (data.has_data) {
                lock.unlock();
                yield();  // 让出CPU，避免忙等待
                lock.lock();
            }
            
            // 生产数据
            data.buffer = producer_id * 10000 + i;
            data.has_data = true;
            data.produced_count++;
            
            if (data.produced_count % 100 == 0) {
                std::cout << "Producer " << producer_id << " produced: " << data.buffer 
                          << ", Total: " << data.produced_count << std::endl;
            }
        }
        
        // 让出CPU，让消费者有机会运行
        yield();
    }
}

// 消费者协程函数
void consumer(SharedData& data, int consumer_id, int iterations) {
    for (int i = 0; i < iterations; ++i) {
        int value = 0;
        {   
            std::unique_lock<std::mutex> lock(data.mutex);
            // 等待缓冲区有数据
            while (!data.has_data) {
                lock.unlock();
                yield();  // 让出CPU，避免忙等待
                lock.lock();
            }
            
            // 消费数据
            value = data.buffer;
            data.has_data = false;
            data.consumed_count++;
            
            if (data.consumed_count % 100 == 0) {
                std::cout << "Consumer " << consumer_id << " consumed: " << value 
                          << ", Total: " << data.consumed_count << std::endl;
            }
        }
        
        // 让出CPU，让生产者有机会运行
        yield();
    }
}

// 简单的协程 yield 测试函数
void simple_coroutine(int id, int iterations) {
    for (int i = 0; i < iterations; ++i) {
        // 模拟一些工作
        volatile int sum = 0;
        for (int j = 0; j < 100; ++j) {
            sum += j;
        }
        
        if (i % 100 == 0) {
            std::cout << "Coroutine " << id << " yielded " << i << " times" << std::endl;
        }
        
        // 让出执行权
        yield();
    }
}

int main() {
    std::cout << "=== Coroutine Scheduler Demo ===" << std::endl;
    
    // 测试1：10个协程，每个协程循环yield 1000次
    const int COROUTINE_COUNT = 10;
    const int ITERATIONS_PER_COROUTINE = 1000;
    
    std::cout << "\nTest 1: " << COROUTINE_COUNT << " coroutines, each yielding " 
              << ITERATIONS_PER_COROUTINE << " times" << std::endl;
    
    // 创建协程
    std::vector<CoroutineScheduler::CoroutineId> coroutine_ids;
    for (int i = 0; i < COROUTINE_COUNT; ++i) {
        auto id = create_coroutine([i, ITERATIONS_PER_COROUTINE]() {
            simple_coroutine(i, ITERATIONS_PER_COROUTINE);
        });
        coroutine_ids.push_back(id);
    }
    
    // 开始计时
    auto start_time = std::chrono::high_resolution_clock::now();
    
    // 调度协程执行
    int active_coroutines = COROUTINE_COUNT;
    while (active_coroutines > 0) {
        active_coroutines = 0;
        for (auto id : coroutine_ids) {
            if (get_status(id) != CoroutineStatus::DEAD) {
                active_coroutines++;
                resume(id);
            }
        }
    }
    
    // 结束计时
    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
    
    std::cout << "\nAll coroutines completed in " << duration.count() << " ms" << std::endl;
    std::cout << "Total operations: " << COROUTINE_COUNT * ITERATIONS_PER_COROUTINE << " yields" << std::endl;
    
    // 测试2：生产者消费者模式
    std::cout << "\nTest 2: Producer-Consumer Pattern" << std::endl;
    
    const int PRODUCERS = 3;
    const int CONSUMERS = 2;
    const int PRODUCE_COUNT = 500;  // 每个生产者生产的数量
    
    SharedData shared_data(PRODUCERS * PRODUCE_COUNT);
    
    // 创建生产者协程
    std::vector<CoroutineScheduler::CoroutineId> producer_ids;
    for (int i = 0; i < PRODUCERS; ++i) {
        auto id = create_coroutine([&shared_data, i, PRODUCE_COUNT]() {
            producer(shared_data, i, PRODUCE_COUNT);
        });
        producer_ids.push_back(id);
    }
    
    // 创建消费者协程
    std::vector<CoroutineScheduler::CoroutineId> consumer_ids;
    int consume_per_consumer = (PRODUCERS * PRODUCE_COUNT + CONSUMERS - 1) / CONSUMERS;
    for (int i = 0; i < CONSUMERS; ++i) {
        auto id = create_coroutine([&shared_data, i, consume_per_consumer]() {
            consumer(shared_data, i, consume_per_consumer);
        });
        consumer_ids.push_back(id);
    }
    
    // 开始计时
    start_time = std::chrono::high_resolution_clock::now();
    
    // 调度协程执行
    active_coroutines = PRODUCERS + CONSUMERS;
    while (active_coroutines > 0) {
        active_coroutines = 0;
        
        // 先调度生产者
        for (auto id : producer_ids) {
            if (get_status(id) != CoroutineStatus::DEAD) {
                active_coroutines++;
                resume(id);
            }
        }
        
        // 再调度消费者
        for (auto id : consumer_ids) {
            if (get_status(id) != CoroutineStatus::DEAD) {
                active_coroutines++;
                resume(id);
            }
        }
    }
    
    // 结束计时
    end_time = std::chrono::high_resolution_clock::now();
    duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
    
    std::cout << "\nProducer-Consumer test completed in " << duration.count() << " ms" << std::endl;
    std::cout << "Produced: " << shared_data.produced_count << ", Consumed: " << shared_data.consumed_count << std::endl;
    
    return 0;
}