#include "HttpServer.h"
#include "../utils/Logger.h"
#include "../utils/Config.h"
#include <httplib.h>
#include <iostream>
#include <sstream>
#include <chrono>

namespace shortlink {

ThreadPool::ThreadPool(size_t num_threads) : stop_(false) {
    for (size_t i = 0; i < num_threads; ++i) {
        workers_.emplace_back([this] {
            while (true) {
                std::function<void()> task;
                
                {   
                    std::unique_lock<std::mutex> lock(this->queue_mutex_);
                    this->condition_.wait(lock, [this] { 
                        return this->stop_ || !this->tasks_.empty(); 
                    });
                    
                    if (this->stop_ && this->tasks_.empty()) {
                        return;
                    }
                    
                    task = std::move(this->tasks_.front());
                    this->tasks_.pop();
                }
                
                try {
                    task();
                } catch (const std::exception& e) {
                    LOG_ERROR("Thread pool task exception: " + std::string(e.what()));
                }
            }
        });
    }
}

ThreadPool::~ThreadPool() {
    {
        std::lock_guard<std::mutex> lock(queue_mutex_);
        stop_ = true;
    }
    
    condition_.notify_all();
    
    for (std::thread& worker : workers_) {
        if (worker.joinable()) {
            worker.join();
        }
    }
}

HttpServer::HttpServer(std::shared_ptr<ShortenService> service, int port)
    : service_(service), port_(port), host_("0.0.0.0") {
    server_ = std::make_shared<httplib::Server>();
    thread_pool_ = std::make_unique<ThreadPool>(CONFIG.thread_pool_size);
    setupRoutes();
}

HttpServer::~HttpServer() {
    stop();
}

bool HttpServer::start() {
    LOG_INFO("Starting Short Link Service on " + host_ + ":" + std::to_string(port_));
    
    try {
        // 启动服务器在后台线程
        std::thread server_thread([this]() {
            if (!server_->listen(host_.c_str(), port_)) {
                LOG_ERROR("Failed to start server on " + host_ + ":" + std::to_string(port_));
            }
        });
        
        server_thread.detach();
        
        // 等待服务器启动
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        
        LOG_INFO("Short Link Service running on http://" + host_ + ":" + std::to_string(port_));
        LOG_INFO("访问 http://127.0.0.1:" + std::to_string(port_) + "/s/abc123 能 302 跳转");
        
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Server start exception: " + std::string(e.what()));
        return false;
    }
}

void HttpServer::stop() {
    if (server_) {
        server_->stop();
        LOG_INFO("Server stopped");
    }
}

void HttpServer::setupRoutes() {
    // 创建短链接
    server_->Post("/api/v1/shorten", [this](const httplib::Request& req, httplib::Response& res) {
        this->handleShorten(req, res);
    });
    
    // 重定向
    server_->Get("/s/(.*)", [this](const httplib::Request& req, httplib::Response& res) {
        this->handleRedirect(req, res);
    });
    
    // 获取统计信息
    server_->Get("/api/v1/links/(\d+)/stats", [this](const httplib::Request& req, httplib::Response& res) {
        this->handleGetStats(req, res);
    });
    
    // 禁用链接
    server_->Post("/api/v1/links/(\d+)/disable", [this](const httplib::Request& req, httplib::Response& res) {
        this->handleDisableLink(req, res);
    });
}

void HttpServer::handleShorten(const httplib::Request& req, httplib::Response& res) {
    try {
        // 解析 JSON 请求体
        auto json = nlohmann::json::parse(req.body);
        
        ShortenService::ShortenRequest request;
        if (!json.contains("long_url") || !json["long_url"].is_string()) {
            res.status = 400;
            res.set_content(R"({"error": "Missing or invalid long_url"})", "application/json");
            return;
        }
        
        request.long_url = json["long_url"];
        
        if (json.contains("custom_alias") && json["custom_alias"].is_string()) {
            request.custom_alias = json["custom_alias"];
        }
        
        if (json.contains("expire_seconds") && json["expire_seconds"].is_number()) {
            request.expire_seconds = json["expire_seconds"];
        }
        
        // 构建 base_url
        std::string base_url = "http://" + req.get_header_value("Host");
        
        // 调用服务
        auto response = service_->shorten(request, base_url);
        
        if (response.success) {
            nlohmann::json result = {
                {"id", response.id},
                {"short_code", response.short_code},
                {"short_url", response.short_url},
                {"long_url", response.long_url}
            };
            res.status = 200;
            res.set_content(result.dump(), "application/json");
        } else {
            res.status = 400;
            res.set_content(R"({"error": ")" + response.error_message + R"("})", "application/json");
        }
    } catch (const nlohmann::json::exception& e) {
        res.status = 400;
        res.set_content(R"({"error": "Invalid JSON format"})", "application/json");
    } catch (const std::exception& e) {
        res.status = 500;
        res.set_content(R"({"error": "Internal server error"})", "application/json");
        LOG_ERROR("Shorten error: " + std::string(e.what()));
    }
}

void HttpServer::handleRedirect(const httplib::Request& req, httplib::Response& res) {
    try {
        std::string code = req.matches[1];
        
        auto info = service_->getRedirectInfo(code);
        
        if (!info.found) {
            res.status = 404;
            res.set_content(R"({"error": "Short link not found"})", "application/json");
            return;
        }
        
        if (info.disabled) {
            res.status = 403;
            res.set_content(R"({"error": "Short link is disabled"})", "application/json");
            return;
        }
        
        if (info.expired) {
            res.status = 410;
            res.set_content(R"({"error": "Short link has expired"})", "application/json");
            return;
        }
        
        // 异步记录访问日志
        executeAsync([this, info, req]() {
            std::string ip = getClientIp(req);
            std::string user_agent = req.get_header_value("User-Agent");
            service_->recordAccess(info.link_id, ip, user_agent);
        });
        
        // 302 重定向
        res.status = 302;
        res.set_header("Location", info.long_url);
    } catch (const std::exception& e) {
        res.status = 500;
        res.set_content(R"({"error": "Internal server error"})", "application/json");
        LOG_ERROR("Redirect error: " + std::string(e.what()));
    }
}

void HttpServer::handleGetStats(const httplib::Request& req, httplib::Response& res) {
    try {
        int64_t id = std::stoll(req.matches[1]);
        
        auto stats = service_->getStats(id);
        
        if (stats.id == 0) {
            res.status = 404;
            res.set_content(R"({"error": "Link not found"})", "application/json");
            return;
        }
        
        // 格式化时间
        auto format_time = [](const std::chrono::system_clock::time_point& tp) -> std::string {
            auto time = std::chrono::system_clock::to_time_t(tp);
            char buffer[20];
            std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", std::localtime(&time));
            return buffer;
        };
        
        nlohmann::json result = {
            {"id", stats.id},
            {"short_code", stats.short_code},
            {"long_url", stats.long_url},
            {"custom_alias", stats.custom_alias.empty() ? nullptr : stats.custom_alias},
            {"created_at", format_time(stats.created_at)},
            {"expire_at", format_time(stats.expire_at)},
            {"disabled", stats.disabled},
            {"total_accesses", stats.total_accesses}
        };
        
        // 添加最近的访问记录
        nlohmann::json logs = nlohmann::json::array();
        for (const auto& log : stats.recent_logs) {
            logs.push_back({
                {"ip", log.ip},
                {"user_agent", log.user_agent},
                {"accessed_at", format_time(log.accessed_at)}
            });
        }
        result["recent_accesses"] = logs;
        
        res.status = 200;
        res.set_content(result.dump(), "application/json");
    } catch (const std::invalid_argument& e) {
        res.status = 400;
        res.set_content(R"({"error": "Invalid link ID"})", "application/json");
    } catch (const std::exception& e) {
        res.status = 500;
        res.set_content(R"({"error": "Internal server error"})", "application/json");
        LOG_ERROR("Get stats error: " + std::string(e.what()));
    }
}

void HttpServer::handleDisableLink(const httplib::Request& req, httplib::Response& res) {
    try {
        int64_t id = std::stoll(req.matches[1]);
        
        bool success = service_->disableLink(id);
        
        if (success) {
            res.status = 200;
            res.set_content(R"({"success": true, "message": "Link disabled successfully"})", "application/json");
        } else {
            res.status = 404;
            res.set_content(R"({"error": "Link not found or already disabled"})", "application/json");
        }
    } catch (const std::invalid_argument& e) {
        res.status = 400;
        res.set_content(R"({"error": "Invalid link ID"})", "application/json");
    } catch (const std::exception& e) {
        res.status = 500;
        res.set_content(R"({"error": "Internal server error"})", "application/json");
        LOG_ERROR("Disable link error: " + std::string(e.what()));
    }
}

std::string HttpServer::getClientIp(const httplib::Request& req) {
    // 检查 X-Forwarded-For 头
    auto it = req.headers.find("X-Forwarded-For");
    if (it != req.headers.end()) {
        std::string xff = it->second;
        size_t pos = xff.find(',');
        if (pos != std::string::npos) {
            return xff.substr(0, pos);
        }
        return xff;
    }
    
    // 检查 X-Real-IP 头
    it = req.headers.find("X-Real-IP");
    if (it != req.headers.end()) {
        return it->second;
    }
    
    // 使用远程地址
    return req.remote_addr;
}

void HttpServer::executeAsync(std::function<void()> task) {
    thread_pool_->enqueue(task);
}

} // namespace shortlink
