#include <iostream>
#include <chrono>
#include <vector>
#include "ObjectPool.h"

// 定义测试结构体
struct Big {
    double d[100];  // 约800字节的大型对象
    
    // 带参数的构造函数
    explicit Big(int x) {
        // 初始化数据（为了让构造函数有实际工作）
        for (int i = 0; i < 100; ++i) {
            d[i] = static_cast<double>(x + i);
        }
    }
    
    // 析构函数（可选，但为了完整性）
    ~Big() {
        // 析构函数可以为空，这里只是为了演示
    }
};

// 使用对象池进行分配测试
void testObjectPool() {
    ObjectPool<Big> pool;
    std::vector<Big*> objects;
    objects.reserve(100);
    
    auto start = std::chrono::high_resolution_clock::now();
    
    // 分配100个对象
    for (int i = 0; i < 100; ++i) {
        objects.push_back(pool.allocate(i));
    }
    
    // 检查对象是否正确构造
    bool correct = true;
    for (int i = 0; i < 100; ++i) {
        if (objects[i]->d[0] != static_cast<double>(i)) {
            correct = false;
            break;
        }
    }
    
    // 释放100个对象
    for (auto obj : objects) {
        pool.deallocate(obj);
    }
    objects.clear();
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
    
    std::cout << "Object Pool Test:" << std::endl;
    std::cout << "  - Execution Time: " << duration << " microseconds" << std::endl;
    std::cout << "  - Objects Constructed Correctly: " << (correct ? "Yes" : "No") << std::endl;
    std::cout << "  - Allocated Count: " << pool.getAllocatedCount() << std::endl;
    std::cout << "  - Peak Memory: " << pool.getPeakMemory() << " bytes" << std::endl;
    std::cout << "  - Current Memory: " << pool.getCurrentMemory() << " bytes" << std::endl;
}

// 使用new/delete进行分配测试
void testNewDelete() {
    std::vector<Big*> objects;
    objects.reserve(100);
    
    auto start = std::chrono::high_resolution_clock::now();
    
    // 分配100个对象
    for (int i = 0; i < 100; ++i) {
        objects.push_back(new Big(i));
    }
    
    // 检查对象是否正确构造
    bool correct = true;
    for (int i = 0; i < 100; ++i) {
        if (objects[i]->d[0] != static_cast<double>(i)) {
            correct = false;
            break;
        }
    }
    
    // 释放100个对象
    for (auto obj : objects) {
        delete obj;
    }
    objects.clear();
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
    
    std::cout << "\nnew/delete Test:" << std::endl;
    std::cout << "  - Execution Time: " << duration << " microseconds" << std::endl;
    std::cout << "  - Objects Constructed Correctly: " << (correct ? "Yes" : "No") << std::endl;
}

// 测试自定义对齐
void testCustomAlignment() {
    // 测试128字节对齐
    struct alignas(128) AlignedType {
        double data[10];
        explicit AlignedType(int x) { for (int i = 0; i < 10; ++i) data[i] = x + i; }
    };
    
    ObjectPool<AlignedType, 128> aligned_pool;
    
    AlignedType* obj = aligned_pool.allocate(42);
    bool aligned = (reinterpret_cast<uintptr_t>(obj) % 128) == 0;
    
    std::cout << "\nCustom Alignment Test:" << std::endl;
    std::cout << "  - 128-byte Alignment Successful: " << (aligned ? "Yes" : "No") << std::endl;
    std::cout << "  - Object Address: " << obj << std::endl;
    
    aligned_pool.deallocate(obj);
}

// 测试PoolObject包装器
void testPoolObjectWrapper() {
    ObjectPool<Big> pool;
    
    {   // 作用域测试自动释放
        PoolObject<Big> obj1(pool, 100);
        PoolObject<Big> obj2(pool, 200);
        
        std::cout << "\nPoolObject Wrapper Test:" << std::endl;
        std::cout << "  - obj1.d[0]: " << obj1->d[0] << std::endl;
        std::cout << "  - obj2.d[0]: " << obj2->d[0] << std::endl;
        std::cout << "  - Intermediate Allocation Count: " << pool.getAllocatedCount() << std::endl;
        
        // 测试移动操作
        PoolObject<Big> obj3 = std::move(obj1);
        std::cout << "  - After Move obj3.d[0]: " << obj3->d[0] << std::endl;
        std::cout << "  - After Move obj1.get(): " << obj1.get() << std::endl;
    }
    
    std::cout << "  - After Scope Exit Allocation Count: " << pool.getAllocatedCount() << std::endl;
}

int main() {
    // 简化测试，只运行一次主要测试
    std::cout << "Object Pool Performance Test" << std::endl;
    std::cout << "==========================" << std::endl;
    
    // 测试对象池
    testObjectPool();
    
    std::cout << "\n--------------------------" << std::endl;
    
    // 测试new/delete
    testNewDelete();
    
    std::cout << "\n--------------------------" << std::endl;
    
    // 简单功能测试
    testCustomAlignment();
    testPoolObjectWrapper();
    
    std::cout << "\nTest Completed!" << std::endl;
    
    return 0;
}