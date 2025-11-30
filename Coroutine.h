#pragma once
#include <windows.h>
#include <functional>
#include <unordered_map>
#include <atomic>
#include <string>

// 协程状态枚举
enum class CoroutineStatus {
    READY,    // 就绪状态
    RUNNING,  // 运行状态
    DEAD      // 结束状态
};

// 协程调度器类
class CoroutineScheduler {
public:
    using CoroutineFunc = std::function<void()>;
    using CoroutineId = uint64_t;
    
    CoroutineScheduler();
    ~CoroutineScheduler();
    
    // 禁止拷贝和移动
    CoroutineScheduler(const CoroutineScheduler&) = delete;
    CoroutineScheduler& operator=(const CoroutineScheduler&) = delete;
    CoroutineScheduler(CoroutineScheduler&&) = delete;
    CoroutineScheduler& operator=(CoroutineScheduler&&) = delete;
    
    // 创建协程，返回协程ID
    CoroutineId create_coroutine(CoroutineFunc func);
    
    // 挂起当前协程
    void yield();
    
    // 恢复指定协程
    bool resume(CoroutineId id);
    
    // 获取协程状态
    CoroutineStatus get_status(CoroutineId id) const;
    
    // 获取当前正在运行的协程ID
    CoroutineId get_current_coroutine_id() const;
    
    // 将状态转换为字符串
    static std::string status_to_string(CoroutineStatus status);

private:
    // 协程上下文结构
    struct CoroutineContext {
        CoroutineId id;
        CoroutineFunc func;
        LPVOID fiber;
        CoroutineStatus status;
        char stack[64 * 1024];  // 64KB 独立栈空间
        
        CoroutineContext(CoroutineId id, CoroutineFunc func);
        ~CoroutineContext();
    };
    
    // 协程入口函数
    static void __stdcall fiber_entry(LPVOID lpParameter);
    
    // 协程ID生成器
    std::atomic<CoroutineId> next_coroutine_id_;
    
    // 协程映射表
    std::unordered_map<CoroutineId, CoroutineContext*> coroutines_;
    
    // 主协程（调度器）的 fiber
    LPVOID main_fiber_;
    
    // 当前运行的协程
    CoroutineContext* current_coroutine_;
};

// 全局协程调度器实例
extern CoroutineScheduler g_scheduler;

// 便捷函数，用于外部调用
inline CoroutineScheduler::CoroutineId create_coroutine(CoroutineScheduler::CoroutineFunc func) {
    return g_scheduler.create_coroutine(func);
}

inline void yield() {
    g_scheduler.yield();
}

inline bool resume(CoroutineScheduler::CoroutineId id) {
    return g_scheduler.resume(id);
}

inline CoroutineStatus get_status(CoroutineScheduler::CoroutineId id) {
    return g_scheduler.get_status(id);
}