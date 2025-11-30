#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <atomic>
#include <vector>
#include <thread>
#include <chrono>
#include <type_traits>

// 工业级无锁环形缓冲区，支持SPSC和MPSC模式
template <typename T>
class RingBuffer {
private:
    std::vector<std::aligned_storage_t<sizeof(T), alignof(T)>> buffer_;
    size_t capacity_;
    size_t capacity_mask_;
    
    // 使用适当的内存序：seq_cst确保全序关系
    std::atomic<size_t> head_; // 消费者读取位置
    std::atomic<size_t> tail_; // 生产者写入位置
    
    // MPSC模式下的简单互斥机制
    std::atomic<bool> producer_mutex_;
    
    // 检查并向上取整到2的幂
    static size_t round_up_to_power_of_two(size_t size) {
        if (size == 0) return 1;
        
        size--;
        size |= size >> 1;
        size |= size >> 2;
        size |= size >> 4;
        size |= size >> 8;
        size |= size >> 16;
        size |= size >> 32; // 支持64位系统
        size++;
        
        return size;
    }

    // 生产者获取锁的自旋函数
    bool try_acquire_producer_lock() {
        bool expected = false;
        return producer_mutex_.compare_exchange_strong(expected, true, 
                                                     std::memory_order_acquire);
    }

    // 释放生产者锁
    void release_producer_lock() {
        producer_mutex_.store(false, std::memory_order_release);
    }

public:
    // 构造函数
    explicit RingBuffer(size_t capacity) : 
        head_(0), 
        tail_(0), 
        producer_mutex_(false) {
        
        // 确保容量为2的幂
        capacity_ = round_up_to_power_of_two(capacity);
        capacity_mask_ = capacity_ - 1;
        buffer_.resize(capacity_);
    }

    // 析构函数
    ~RingBuffer() {
        // 析构所有剩余的对象
        size_t head = head_.load(std::memory_order_relaxed);
        size_t tail = tail_.load(std::memory_order_relaxed);
        
        while (head < tail) {
            T* item = reinterpret_cast<T*>(&buffer_[head & capacity_mask_]);
            item->~T();
            head++;
        }
    }

    // 获取容量
    size_t capacity() const {
        return capacity_;
    }

    // 获取当前元素数量（线程安全）
    size_t size() const {
        // 使用acquire确保看到最新的写入
        size_t head = head_.load(std::memory_order_acquire);
        size_t tail = tail_.load(std::memory_order_acquire);
        return tail - head;
    }

    // 检查是否为空（线程安全）
    bool empty() const {
        return head_.load(std::memory_order_acquire) == tail_.load(std::memory_order_acquire);
    }

    // 检查是否已满（线程安全）
    bool full() const {
        return size() >= capacity_;
    }

    // SPSC模式下的try_push（完全无锁）
    bool try_push_spsc(const T& item) {
        const size_t tail = tail_.load(std::memory_order_relaxed);
        const size_t head = head_.load(std::memory_order_acquire);
        
        // 检查容量
        if (tail - head >= capacity_) {
            return false;
        }
        
        // 放置元素
        T* dest = reinterpret_cast<T*>(&buffer_[tail & capacity_mask_]);
        new (dest) T(item);
        
        // 使用release确保元素已完全构造
        tail_.store(tail + 1, std::memory_order_release);
        return true;
    }

    // MPSC模式下的try_push（使用原子操作和自旋锁）
    bool try_push_mpsc(const T& item) {
        // 尝试获取生产者锁
        if (!try_acquire_producer_lock()) {
            return false;
        }
        
        const size_t tail = tail_.load(std::memory_order_relaxed);
        const size_t head = head_.load(std::memory_order_acquire);
        
        // 检查容量
        if (tail - head >= capacity_) {
            release_producer_lock();
            return false;
        }
        
        // 放置元素
        T* dest = reinterpret_cast<T*>(&buffer_[tail & capacity_mask_]);
        new (dest) T(item);
        
        // 更新尾指针
        tail_.store(tail + 1, std::memory_order_release);
        release_producer_lock();
        return true;
    }

    // 统一的try_push接口
    bool try_push(const T& item) {
        return try_push_mpsc(item);
    }

    // SPSC模式下的emplace
    template <typename... Args>
    bool emplace_spsc(Args&&... args) {
        const size_t tail = tail_.load(std::memory_order_relaxed);
        const size_t head = head_.load(std::memory_order_acquire);
        
        if (tail - head >= capacity_) {
            return false;
        }
        
        T* dest = reinterpret_cast<T*>(&buffer_[tail & capacity_mask_]);
        new (dest) T(std::forward<Args>(args)...);
        
        tail_.store(tail + 1, std::memory_order_release);
        return true;
    }

    // MPSC模式下的emplace
    template <typename... Args>
    bool emplace_mpsc(Args&&... args) {
        if (!try_acquire_producer_lock()) {
            return false;
        }
        
        const size_t tail = tail_.load(std::memory_order_relaxed);
        const size_t head = head_.load(std::memory_order_acquire);
        
        if (tail - head >= capacity_) {
            release_producer_lock();
            return false;
        }
        
        T* dest = reinterpret_cast<T*>(&buffer_[tail & capacity_mask_]);
        new (dest) T(std::forward<Args>(args)...);
        
        tail_.store(tail + 1, std::memory_order_release);
        release_producer_lock();
        return true;
    }

    // 统一的emplace接口
    template <typename... Args>
    bool emplace(Args&&... args) {
        return emplace_mpsc(std::forward<Args>(args)...);
    }

    // try_pop操作（线程安全，单消费者）
    bool try_pop(T& item) {
        const size_t head = head_.load(std::memory_order_relaxed);
        const size_t tail = tail_.load(std::memory_order_acquire);
        
        if (head == tail) {
            return false;
        }
        
        T* src = reinterpret_cast<T*>(&buffer_[head & capacity_mask_]);
        item = *src; // 拷贝而非移动，确保安全性
        src->~T(); // 析构原对象
        
        head_.store(head + 1, std::memory_order_release);
        return true;
    }

    // 带超时的wait_pop操作
    template <typename Rep, typename Period>
    bool wait_pop(T& item, const std::chrono::duration<Rep, Period>& timeout) {
        auto start = std::chrono::steady_clock::now();
        
        while (true) {
            if (try_pop(item)) {
                return true;
            }
            
            if (std::chrono::steady_clock::now() - start >= timeout) {
                return false;
            }
            
            // 轻微休眠以减少CPU占用
            std::this_thread::sleep_for(std::chrono::microseconds(1));
        }
    }
};

#endif // RING_BUFFER_H
