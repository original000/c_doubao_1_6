#ifndef THREAD_POOL_H
#define THREAD_POOL_H

#include "LockFreeQueue.h"
#include <vector>
#include <functional>
#include <future>
#include <atomic>
#include <memory>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>

class ThreadPool {
private:
    using Task = std::function<void()>;
    
    std::vector<std::unique_ptr<LockFreeQueue<Task>>> local_queues;
    std::atomic<size_t> next_task_index;
    std::vector<std::thread> workers;
    std::mutex global_mutex;
    std::queue<Task> global_queue;
    std::atomic<bool> stop;
    std::atomic<size_t> active_workers;
    std::condition_variable cv;
    std::condition_variable cv_finish;
    
    // 工作线程函数
    void worker_thread(size_t thread_id);
    
    // 从本地队列或全局队列获取任务，或尝试窃取任务
    bool get_task(Task& task, size_t thread_id);
    
    // 尝试窃取其他线程的任务
    bool steal_task(Task& task, size_t thread_id);
    
public:
    // 构造函数
    explicit ThreadPool(size_t thread_count = std::thread::hardware_concurrency());
    
    // 析构函数
    ~ThreadPool();
    
    // 提交单个任务
    template <typename F, typename... Args>
    auto submit(F&& f, Args&&... args) -> std::future<typename std::result_of<F(Args...)>::type>;
    
    // 批量提交任务
    template <typename Container>
    void submit_batch(const Container& tasks);
    
    // 设置线程数量
    void set_thread_count(size_t thread_count);
    
    // 等待所有任务完成
    void wait_for_completion();
    
    // 获取当前活跃线程数
    size_t get_active_thread_count() const {
        return active_workers.load();
    }
    
    // 获取当前线程池大小
    size_t get_thread_count() const {
        return workers.size();
    }
};

// 模板函数实现
template <typename F, typename... Args>
auto ThreadPool::submit(F&& f, Args&&... args) -> std::future<typename std::result_of<F(Args...)>::type> {
    using return_type = typename std::result_of<F(Args...)>::type;
    
    auto task = std::make_shared<std::packaged_task<return_type()>>(
        std::bind(std::forward<F>(f), std::forward<Args>(args)...)
    );
    
    std::future<return_type> result = task->get_future();
    
    Task wrapper = [task]() {
        (*task)();
    };
    
    // 获取线程ID，决定将任务放入哪个队列
    size_t thread_id = next_task_index.fetch_add(1, std::memory_order_relaxed) % local_queues.size();
    
    // 优先放入本地队列
    if (!stop.load()) {
        local_queues[thread_id]->push_back(wrapper);
        cv.notify_one();
    } else {
        // 如果线程池已停止，在调用线程中执行任务
        wrapper();
    }
    
    return result;
}

template <typename Container>
void ThreadPool::submit_batch(const Container& tasks) {
    for (const auto& task : tasks) {
        submit(task);
    }
}

#endif // THREAD_POOL_H