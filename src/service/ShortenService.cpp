#include "ShortenService.h"
#include "../utils/Logger.h"
#include <regex>
#include <chrono>

namespace shortlink {

ShortenService::ShortenService(std::shared_ptr<SqliteStorage> storage, size_t cache_capacity)
    : storage_(storage) {
    code_to_url_cache_ = std::make_unique<StringStringCache>(cache_capacity);
}

ShortenService::ShortenResponse ShortenService::shorten(const ShortenRequest& request, const std::string& base_url) {
    ShortenResponse response;
    
    // 验证URL
    if (!isValidUrl(request.long_url)) {
        response.success = false;
        response.error_message = "Invalid URL";
        return response;
    }
    
    // 验证自定义别名
    if (!request.custom_alias.empty() && !isValidCustomAlias(request.custom_alias)) {
        response.success = false;
        response.error_message = "Invalid custom alias";
        return response;
    }
    
    // 检查自定义别名是否已存在
    if (!request.custom_alias.empty()) {
        auto existing = storage_->getShortLinkByCode(request.custom_alias);
        if (existing) {
            response.success = false;
            response.error_message = "Custom alias already exists";
            return response;
        }
    }
    
    // 创建短链接记录
    ShortLink link;
    link.long_url = request.long_url;
    link.custom_alias = request.custom_alias;
    link.created_at = std::chrono::system_clock::now();
    
    if (request.expire_seconds > 0) {
        link.expire_at = link.created_at + std::chrono::seconds(request.expire_seconds);
    } else {
        // 设置为100年后过期
        link.expire_at = link.created_at + std::chrono::hours(24 * 365 * 100);
    }
    
    link.disabled = false;
    
    // 先插入数据库获取ID，然后更新short_code
    link.id = storage_->createShortLink(link);
    if (link.id <= 0) {
        response.success = false;
        response.error_message = "Failed to create short link";
        return response;
    }
    
    // 生成短码
    link.short_code = generateShortCode(link.id);
    
    // 更新数据库中的short_code
    ShortLink update_link = link;
    storage_->createShortLink(update_link);
    
    // 构建响应
    response.success = true;
    response.id = link.id;
    response.short_code = link.short_code;
    response.long_url = link.long_url;
    
    if (!link.custom_alias.empty()) {
        response.short_url = base_url + "/s/" + link.custom_alias;
    } else {
        response.short_url = base_url + "/s/" + link.short_code;
    }
    
    LOG_INFO("Created short link: " + response.short_code + " -> " + response.long_url);
    
    return response;
}

ShortenService::RedirectInfo ShortenService::getRedirectInfo(const std::string& code) {
    RedirectInfo info;
    
    // 先查缓存
    if (code_to_url_cache_->get(code, info.long_url)) {
        info.found = true;
        info.disabled = false;
        info.expired = false;
        // 从缓存中无法获取link_id，需要从数据库查询
        auto link = storage_->getShortLinkByCode(code);
        if (link) {
            info.link_id = link->id;
            info.disabled = link->disabled;
            info.expired = link->expire_at < std::chrono::system_clock::now();
        }
        return info;
    }
    
    // 从数据库查询
    auto link = storage_->getShortLinkByCode(code);
    if (!link) {
        info.found = false;
        return info;
    }
    
    info.found = true;
    info.link_id = link->id;
    info.long_url = link->long_url;
    info.disabled = link->disabled;
    info.expired = link->expire_at < std::chrono::system_clock::now();
    
    // 如果链接有效，加入缓存
    if (!info.disabled && !info.expired) {
        code_to_url_cache_->put(code, info.long_url);
    }
    
    return info;
}

void ShortenService::recordAccess(int64_t link_id, const std::string& ip, const std::string& user_agent) {
    AccessLog log;
    log.link_id = link_id;
    log.ip = ip;
    log.user_agent = user_agent;
    log.accessed_at = std::chrono::system_clock::now();
    
    storage_->recordAccessLog(log);
}

LinkStats ShortenService::getStats(int64_t id) {
    return storage_->getLinkStats(id);
}

bool ShortenService::disableLink(int64_t id) {
    bool success = storage_->disableShortLink(id);
    if (success) {
        // 获取链接信息以清除缓存
        auto link = storage_->getShortLinkById(id);
        if (link) {
            code_to_url_cache_->remove(link->short_code);
            if (!link->custom_alias.empty()) {
                code_to_url_cache_->remove(link->custom_alias);
            }
        }
        LOG_INFO("Disabled short link: " + std::to_string(id));
    }
    return success;
}

std::string ShortenService::generateShortCode(int64_t id) {
    return storage_->idToCode(id);
}

bool ShortenService::isValidUrl(const std::string& url) {
    // 简单的URL验证
    if (url.empty() || url.length() > 2048) {
        return false;
    }
    
    std::regex url_regex(
        R"(^(https?://)?([\da-z.-]+)\.([a-z.]{2,6})([/\w .-]*)*/?$)",
        std::regex::optimize
    );
    
    return std::regex_match(url, url_regex);
}

bool ShortenService::isValidCustomAlias(const std::string& alias) {
    // 自定义别名规则：只能包含字母、数字、下划线，长度在3-20之间
    if (alias.empty() || alias.length() < 3 || alias.length() > 20) {
        return false;
    }
    
    std::regex alias_regex("^[a-zA-Z0-9_]+", std::regex::optimize);
    return std::regex_match(alias, alias_regex);
}

} // namespace shortlink
