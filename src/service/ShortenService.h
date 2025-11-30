#pragma once
#include <string>
#include <shared_ptr>
#include "../storage/SqliteStorage.h"
#include "../cache/LRUCache.h"
#include "../model/ShortLink.h"
#include "../model/Stats.h"

namespace shortlink {

class ShortenService {
public:
    ShortenService(std::shared_ptr<SqliteStorage> storage, size_t cache_capacity = 10000);
    
    // 创建短链接
    struct ShortenRequest {
        std::string long_url;
        std::string custom_alias;
        int expire_seconds = 0; // 0 表示永不过期
    };
    
    struct ShortenResponse {
        bool success;
        std::string error_message;
        int64_t id;
        std::string short_code;
        std::string short_url;
        std::string long_url;
    };
    
    ShortenResponse shorten(const ShortenRequest& request, const std::string& base_url);
    
    // 根据短码获取长链接（用于重定向）
    struct RedirectInfo {
        bool found;
        bool disabled;
        bool expired;
        std::string long_url;
        int64_t link_id;
    };
    
    RedirectInfo getRedirectInfo(const std::string& code);
    
    // 记录访问日志
    void recordAccess(int64_t link_id, const std::string& ip, const std::string& user_agent);
    
    // 获取统计信息
    LinkStats getStats(int64_t id);
    
    // 禁用短链接
    bool disableLink(int64_t id);
    
private:
    std::shared_ptr<SqliteStorage> storage_;
    std::unique_ptr<StringStringCache> code_to_url_cache_;
    std::mutex service_mutex_;
    
    // 生成短码
    std::string generateShortCode(int64_t id);
    
    // 验证URL
    bool isValidUrl(const std::string& url);
    
    // 验证自定义别名
    bool isValidCustomAlias(const std::string& alias);
};

} // namespace shortlink
