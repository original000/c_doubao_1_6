#ifndef OBJECTPOOL_H
#define OBJECTPOOL_H

#include <cstddef>
#include <mutex>
#include <atomic>
#include <memory>
#include <type_traits>

// 通用对象池类模板
template <typename T, size_t Align = alignof(T)>
class ObjectPool {
private:
    // 自由链表节点结构
    struct FreeNode {
        FreeNode* next;
    };

    // 计算对齐后的块大小
    static constexpr size_t getAlignedSize() {
        size_t baseSize = sizeof(T);
        size_t nodeSize = sizeof(FreeNode);
        // 取T大小和FreeNode大小的较大值作为基础
        size_t maxSize = (baseSize > nodeSize) ? baseSize : nodeSize;
        // 向上对齐到指定的对齐值
        return (maxSize + Align - 1) & ~(Align - 1);
    }

    // 内存块大小（对齐后）
    static constexpr size_t BLOCK_SIZE = getAlignedSize();

    // 成员变量
    FreeNode* free_list;       // 自由链表头指针
    std::mutex mtx;            // 互斥锁保证线程安全
    std::atomic<size_t> allocated_count;  // 已分配对象数量
    std::atomic<size_t> peak_memory;      // 峰值内存使用量
    std::atomic<size_t> total_memory;     // 当前总内存使用量

    // 从内存块获取自由节点指针（类型转换）
    FreeNode* blockToNode(void* block) {
        return reinterpret_cast<FreeNode*>(block);
    }

    // 从自由节点获取内存块指针（类型转换）
    void* nodeToBlock(FreeNode* node) {
        return static_cast<void*>(node);
    }

    // 分配单个内存块
    void* allocateBlock() {
        void* block = operator new(BLOCK_SIZE);
        total_memory.fetch_add(BLOCK_SIZE, std::memory_order_relaxed);
        
        // 更新峰值内存使用量
        size_t current = total_memory.load(std::memory_order_relaxed);
        size_t peak = peak_memory.load(std::memory_order_relaxed);
        while (current > peak && 
               !peak_memory.compare_exchange_weak(peak, current, 
                                                  std::memory_order_relaxed)) {
            // 继续尝试更新峰值
        }
        
        return block;
    }

public:
    // 构造函数
    ObjectPool() : free_list(nullptr), allocated_count(0), peak_memory(0), total_memory(0) {}

    // 析构函数
    ~ObjectPool() {
        // 释放所有内存块
        FreeNode* current = free_list;
        while (current != nullptr) {
            FreeNode* next = current->next;
            operator delete(nodeToBlock(current));
            current = next;
        }
    }

    // 禁止拷贝和移动
    ObjectPool(const ObjectPool&) = delete;
    ObjectPool& operator=(const ObjectPool&) = delete;
    ObjectPool(ObjectPool&&) = delete;
    ObjectPool& operator=(ObjectPool&&) = delete;

    // 分配对象
    template <typename... Args>
    T* allocate(Args&&... args) {
        void* memory = nullptr;
        
        // 尝试从自由链表获取内存块
        {
            std::lock_guard<std::mutex> lock(mtx);
            if (free_list != nullptr) {
                memory = nodeToBlock(free_list);
                free_list = free_list->next;
            }
        }
        
        // 如果自由链表为空，则分配新内存块
        if (memory == nullptr) {
            memory = allocateBlock();
        }
        
        // 在分配的内存上构造对象
        T* object = new (memory) T(std::forward<Args>(args)...);
        allocated_count.fetch_add(1, std::memory_order_relaxed);
        
        return object;
    }

    // 释放对象
    void deallocate(T* object) {
        if (object == nullptr) return;
        
        // 调用对象的析构函数
        object->~T();
        
        // 将内存块放回自由链表
        {
            std::lock_guard<std::mutex> lock(mtx);
            FreeNode* node = blockToNode(static_cast<void*>(object));
            node->next = free_list;
            free_list = node;
        }
        
        allocated_count.fetch_sub(1, std::memory_order_relaxed);
    }

    // 获取已分配对象数量
    size_t getAllocatedCount() const {
        return allocated_count.load(std::memory_order_relaxed);
    }

    // 获取峰值内存使用量（字节）
    size_t getPeakMemory() const {
        return peak_memory.load(std::memory_order_relaxed);
    }

    // 获取当前内存使用量（字节）
    size_t getCurrentMemory() const {
        return total_memory.load(std::memory_order_relaxed);
    }
};

// 包装类，用于RAII管理从对象池分配的对象
template <typename T, size_t Align = alignof(T)>
class PoolObject {
private:
    ObjectPool<T, Align>& pool;
    T* object;

public:
    // 构造函数
    template <typename... Args>
    PoolObject(ObjectPool<T, Align>& p, Args&&... args)
        : pool(p), object(p.allocate(std::forward<Args>(args)...)) {}

    // 析构函数
    ~PoolObject() {
        if (object != nullptr) {
            pool.deallocate(object);
        }
    }

    // 禁止拷贝
    PoolObject(const PoolObject&) = delete;
    PoolObject& operator=(const PoolObject&) = delete;

    // 允许移动
    PoolObject(PoolObject&& other) noexcept
        : pool(other.pool), object(other.object) {
        other.object = nullptr;
    }

    PoolObject& operator=(PoolObject&& other) noexcept {
        if (this != &other) {
            if (object != nullptr) {
                pool.deallocate(object);
            }
            object = other.object;
            other.object = nullptr;
        }
        return *this;
    }

    // 解引用操作符
    T& operator*() const {
        return *object;
    }

    // 成员访问操作符
    T* operator->() const {
        return object;
    }

    // 获取原始指针
    T* get() const {
        return object;
    }
};

#endif // OBJECTPOOL_H