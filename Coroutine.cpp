#include "Coroutine.h"
#include <iostream>

// 全局协程调度器实例
CoroutineScheduler g_scheduler;

// 协程上下文构造函数
CoroutineScheduler::CoroutineContext::CoroutineContext(CoroutineId id, CoroutineFunc func)
    : id(id), func(std::move(func)), status(CoroutineStatus::READY) {
    // 创建 fiber，初始时不分配栈，后续在 fiber_entry 中设置
    fiber = CreateFiber(0, fiber_entry, this);
    if (!fiber) {
        throw std::runtime_error("Failed to create fiber");
    }
}

// 协程上下文析构函数
CoroutineScheduler::CoroutineContext::~CoroutineContext() {
    if (fiber) {
        DeleteFiber(fiber);
        fiber = nullptr;
    }
}

// 协程调度器构造函数
CoroutineScheduler::CoroutineScheduler() 
    : next_coroutine_id_(1), current_coroutine_(nullptr) {
    // 将当前线程转换为 fiber
    main_fiber_ = ConvertThreadToFiber(nullptr);
    if (!main_fiber_) {
        throw std::runtime_error("Failed to convert thread to fiber");
    }
}

// 协程调度器析构函数
CoroutineScheduler::~CoroutineScheduler() {
    // 清理所有协程
    for (auto& pair : coroutines_) {
        delete pair.second;
    }
    coroutines_.clear();
    
    // 将线程转换回普通线程
    if (main_fiber_) {
        ConvertFiberToThread();
        main_fiber_ = nullptr;
    }
}

// 协程入口函数
void __stdcall CoroutineScheduler::fiber_entry(LPVOID lpParameter) {
    CoroutineContext* context = static_cast<CoroutineContext*>(lpParameter);
    CoroutineScheduler* scheduler = &g_scheduler;
    
    // 更新当前运行的协程
    scheduler->current_coroutine_ = context;
    context->status = CoroutineStatus::RUNNING;
    
    try {
        // 执行协程函数
        if (context->func) {
            context->func();
        }
    } catch (const std::exception& e) {
        std::cerr << "Exception in coroutine " << context->id << ": " << e.what() << std::endl;
    } catch (...) {
        std::cerr << "Unknown exception in coroutine " << context->id << std::endl;
    }
    
    // 协程执行完毕，标记为 DEAD
    context->status = CoroutineStatus::DEAD;
    
    // 切回主协程
    scheduler->current_coroutine_ = nullptr;
    SwitchToFiber(scheduler->main_fiber_);
}

// 创建协程
CoroutineScheduler::CoroutineId CoroutineScheduler::create_coroutine(CoroutineFunc func) {
    CoroutineId id = next_coroutine_id_++;
    CoroutineContext* context = new CoroutineContext(id, std::move(func));
    coroutines_[id] = context;
    return id;
}

// 挂起当前协程
void CoroutineScheduler::yield() {
    if (!current_coroutine_) {
        throw std::runtime_error("yield() called from main thread");
    }
    
    // 保存当前协程上下文
    CoroutineContext* current = current_coroutine_;
    current->status = CoroutineStatus::READY;
    
    // 切回主协程
    current_coroutine_ = nullptr;
    SwitchToFiber(main_fiber_);
    
    // 当被恢复时，会从这里继续执行
    current_coroutine_ = current;
    current->status = CoroutineStatus::RUNNING;
}

// 恢复指定协程
bool CoroutineScheduler::resume(CoroutineId id) {
    auto it = coroutines_.find(id);
    if (it == coroutines_.end()) {
        return false;
    }
    
    CoroutineContext* target = it->second;
    if (target->status != CoroutineStatus::READY) {
        return false;
    }
    
    // 保存当前状态
    CoroutineContext* previous = current_coroutine_;
    
    // 切换到目标协程
    current_coroutine_ = target;
    target->status = CoroutineStatus::RUNNING;
    SwitchToFiber(target->fiber);
    
    // 当被切回时，会从这里继续执行
    current_coroutine_ = previous;
    
    // 检查目标协程是否已经结束
    if (target->status == CoroutineStatus::DEAD) {
        // 清理已结束的协程
        delete target;
        coroutines_.erase(id);
    }
    
    return true;
}

// 获取协程状态
CoroutineStatus CoroutineScheduler::get_status(CoroutineId id) const {
    auto it = coroutines_.find(id);
    if (it == coroutines_.end()) {
        return CoroutineStatus::DEAD;  // 不存在的协程视为已死亡
    }
    return it->second->status;
}

// 获取当前正在运行的协程ID
CoroutineScheduler::CoroutineId CoroutineScheduler::get_current_coroutine_id() const {
    if (current_coroutine_) {
        return current_coroutine_->id;
    }
    return 0;  // 0 表示主线程
}

// 将状态转换为字符串
std::string CoroutineScheduler::status_to_string(CoroutineStatus status) {
    switch (status) {
        case CoroutineStatus::READY:
            return "READY";
        case CoroutineStatus::RUNNING:
            return "RUNNING";
        case CoroutineStatus::DEAD:
            return "DEAD";
        default:
            return "UNKNOWN";
    }
}