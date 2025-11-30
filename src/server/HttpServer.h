#pragma once
#include <string>
#include <memory>
#include <vector>
#include <thread>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <functional>
#include "../service/ShortenService.h"

// 单文件头库 forward declaration
namespace httplib {
    class Server;
}

namespace shortlink {

// 线程池类
class ThreadPool {
public:
    explicit ThreadPool(size_t num_threads);
    ~ThreadPool();
    
    // 添加任务到线程池
    template<typename F, typename... Args>
    void enqueue(F&& f, Args&&... args);
    
private:
    std::vector<std::thread> workers_;
    std::queue<std::function<void()>> tasks_;
    std::mutex queue_mutex_;
    std::condition_variable condition_;
    bool stop_;
};

class HttpServer {
public:
    HttpServer(std::shared_ptr<ShortenService> service, int port = 8080);
    ~HttpServer();
    
    // 启动服务器
    bool start();
    
    // 停止服务器
    void stop();
    
private:
    std::shared_ptr<httplib::Server> server_;
    std::shared_ptr<ShortenService> service_;
    std::unique_ptr<ThreadPool> thread_pool_;
    int port_;
    std::string host_;
    
    // 初始化路由
    void setupRoutes();
    
    // 处理创建短链接请求
    void handleShorten(const httplib::Request& req, httplib::Response& res);
    
    // 处理重定向请求
    void handleRedirect(const httplib::Request& req, httplib::Response& res);
    
    // 处理获取统计信息请求
    void handleGetStats(const httplib::Request& req, httplib::Response& res);
    
    // 处理禁用链接请求
    void handleDisableLink(const httplib::Request& req, httplib::Response& res);
    
    // 获取客户端IP
    std::string getClientIp(const httplib::Request& req);
    
    // 异步执行任务
    void executeAsync(std::function<void()> task);
};

// ThreadPool 模板方法实现
template<typename F, typename... Args>
void ThreadPool::enqueue(F&& f, Args&&... args) {
    auto task = std::make_shared<std::function<void()>>(
        std::bind(std::forward<F>(f), std::forward<Args>(args)...)
    );
    
    {
        std::lock_guard<std::mutex> lock(queue_mutex_);
        if (stop_) {
            throw std::runtime_error("enqueue on stopped ThreadPool");
        }
        tasks_.push([task]() { (*task)(); });
    }
    
    condition_.notify_one();
}

} // namespace shortlink
