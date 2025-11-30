#ifndef LOCK_FREE_QUEUE_H
#define LOCK_FREE_QUEUE_H

#include <atomic>
#include <memory>
#include <iostream>

// 单生产者单消费者的无锁双端队列实现
// 用于任务窃取算法中的本地任务队列
template <typename T>
class LockFreeQueue {
private:
    struct Node {
        std::shared_ptr<T> data;
        Node* next;
        
        Node() : next(nullptr) {}
    };
    
    std::atomic<Node*> head;
    std::atomic<Node*> tail;
    
    // 辅助函数：从头部弹出节点
    Node* pop_head() {
        Node* const old_head = head.load(std::memory_order_relaxed);
        if (old_head == tail.load(std::memory_order_relaxed)) {
            return nullptr; // 队列为空或处于中间状态
        }
        head.store(old_head->next, std::memory_order_relaxed);
        return old_head;
    }
    
public:
    LockFreeQueue() {
        Node* dummy = new Node();
        head.store(dummy, std::memory_order_relaxed);
        tail.store(dummy, std::memory_order_relaxed);
    }
    
    ~LockFreeQueue() {
        T dummy;
        while (try_pop_front(dummy)) {}
        delete head.load(std::memory_order_relaxed);
    }
    
    // 从尾部添加元素（生产者使用）
    void push_back(const T& item) {
        std::shared_ptr<T> new_data(std::make_shared<T>(item));
        Node* p = new Node();
        Node* const old_tail = tail.load(std::memory_order_relaxed);
        old_tail->data.swap(new_data);
        old_tail->next = p;
        tail.store(p, std::memory_order_relaxed);
    }
    
    // 从头部弹出元素（消费者使用）
    bool try_pop_front(T& item) {
        Node* old_head = pop_head();
        if (!old_head) {
            return false;
        }
        std::shared_ptr<T> const res(std::move(old_head->data));
        delete old_head;
        item = *res;
        return true;
    }
    
    // 从尾部弹出元素（任务窃取时使用）
    bool try_pop_back(T& item) {
        Node* const old_head = head.load(std::memory_order_relaxed);
        Node* old_tail = tail.load(std::memory_order_relaxed);
        Node* next = old_head->next;
        
        if (old_head == old_tail) {
            // 队列为空
            if (!next) {
                return false;
            }
            // 正在添加新节点
            tail.compare_exchange_strong(old_tail, next, std::memory_order_relaxed);
        } else {
            // 队列不为空，尝试从尾部窃取
            if (next == old_tail) {
                // 只有一个元素，不能从尾部窃取（避免竞争）
                return false;
            }
            // 遍历找到倒数第二个节点
            Node* prev = old_head;
            while (prev->next != old_tail) {
                prev = prev->next;
            }
            
            // 尝试更新tail
            if (tail.compare_exchange_strong(old_tail, prev, std::memory_order_relaxed)) {
                std::shared_ptr<T> const res(std::move(old_tail->data));
                delete old_tail;
                item = *res;
                return true;
            }
        }
        return false;
    }
    
    // 检查队列是否为空
    bool empty() const {
        return head.load(std::memory_order_relaxed) == tail.load(std::memory_order_relaxed);
    }
};

#endif // LOCK_FREE_QUEUE_H