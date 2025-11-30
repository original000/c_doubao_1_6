#include "ThreadPool.h"
#include <iostream>
#include <algorithm>

ThreadPool::ThreadPool(size_t thread_count) : 
    next_task_index(0), 
    stop(false), 
    active_workers(0) {
    
    // 初始化本地队列
    local_queues.resize(thread_count);
    for (size_t i = 0; i < thread_count; ++i) {
        local_queues[i] = std::make_unique<LockFreeQueue<Task>>();
    }
    
    // 创建工作线程
    workers.reserve(thread_count);
    for (size_t i = 0; i < thread_count; ++i) {
        workers.emplace_back(&ThreadPool::worker_thread, this, i);
    }
}

ThreadPool::~ThreadPool() {
    // 设置停止标志
    stop.store(true, std::memory_order_relaxed);
    cv.notify_all();
    
    // 等待所有线程结束
    for (auto& worker : workers) {
        if (worker.joinable()) {
            worker.join();
        }
    }
}

void ThreadPool::worker_thread(size_t thread_id) {
    while (!stop.load(std::memory_order_relaxed)) {
        Task task;
        
        if (get_task(task, thread_id)) {
            active_workers.fetch_add(1, std::memory_order_relaxed);
            task();
            active_workers.fetch_sub(1, std::memory_order_relaxed);
            
            // 通知可能在等待的线程
            cv_finish.notify_one();
        } else {
            // 没有任务，等待新任务
            std::unique_lock<std::mutex> lock(global_mutex);
            cv.wait_for(lock, std::chrono::milliseconds(100), [this] {
                return stop.load() || !global_queue.empty();
            });
        }
    }
    
    // 处理剩余任务
    Task task;
    while (get_task(task, thread_id)) {
        task();
    }
}

bool ThreadPool::get_task(Task& task, size_t thread_id) {
    // 1. 尝试从本地队列获取任务
    if (local_queues[thread_id]->try_pop_front(task)) {
        return true;
    }
    
    // 2. 尝试从全局队列获取任务
    {    
        std::lock_guard<std::mutex> lock(global_mutex);
        if (!global_queue.empty()) {
            task = std::move(global_queue.front());
            global_queue.pop();
            return true;
        }
    }
    
    // 3. 尝试窃取其他线程的任务
    return steal_task(task, thread_id);
}

bool ThreadPool::steal_task(Task& task, size_t thread_id) {
    // 遍历其他线程的队列，尝试窃取任务
    for (size_t i = 0; i < local_queues.size(); ++i) {
        if (i != thread_id) {
            if (local_queues[i]->try_pop_back(task)) {
                return true;
            }
        }
    }
    return false;
}

void ThreadPool::set_thread_count(size_t thread_count) {
    size_t current_count = workers.size();
    
    if (thread_count == current_count) {
        return;
    }
    
    if (thread_count < current_count) {
        // 减少线程数
        stop.store(true, std::memory_order_relaxed);
        cv.notify_all();
        
        // 等待多余的线程结束
        while (workers.size() > thread_count) {
            if (workers.back().joinable()) {
                workers.back().join();
            }
            workers.pop_back();
            local_queues.pop_back();
        }
        
        // 重新启用线程池
        stop.store(false, std::memory_order_relaxed);
    } else {
        // 增加线程数
        local_queues.resize(thread_count);
        workers.reserve(thread_count);
        
        for (size_t i = current_count; i < thread_count; ++i) {
            local_queues[i] = std::make_unique<LockFreeQueue<Task>>();
            workers.emplace_back(&ThreadPool::worker_thread, this, i);
        }
    }
}

void ThreadPool::wait_for_completion() {
    std::unique_lock<std::mutex> lock(global_mutex);
    cv_finish.wait(lock, [this] {
        // 检查是否所有队列都为空且没有活跃的工作线程
        bool all_queues_empty = global_queue.empty();
        for (const auto& queue : local_queues) {
            if (!queue->empty()) {
                all_queues_empty = false;
                break;
            }
        }
        return all_queues_empty && active_workers.load() == 0;
    });
}