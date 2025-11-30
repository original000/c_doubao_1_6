#pragma once
#include <list>
#include <unordered_map>
#include <mutex>
#include <string>

namespace shortlink {

template <typename Key, typename Value>
class LRUCache {
public:
    explicit LRUCache(size_t capacity)
        : capacity_(capacity) {}
    
    void put(const Key& key, const Value& value) {
        std::lock_guard<std::mutex> lock(mutex_);
        
        auto it = cache_.find(key);
        if (it != cache_.end()) {
            // Update existing value
            list_.erase(it->second);
            list_.push_front({key, value});
            cache_[key] = list_.begin();
        } else {
            // Add new value
            if (cache_.size() >= capacity_) {
                // Remove least recently used
                auto last = list_.back();
                cache_.erase(last.first);
                list_.pop_back();
            }
            list_.push_front({key, value});
            cache_[key] = list_.begin();
        }
    }
    
    bool get(const Key& key, Value& value) {
        std::lock_guard<std::mutex> lock(mutex_);
        
        auto it = cache_.find(key);
        if (it == cache_.end()) {
            return false;
        }
        
        // Move to front to mark as recently used
        list_.splice(list_.begin(), list_, it->second);
        value = it->second->second;
        return true;
    }
    
    void remove(const Key& key) {
        std::lock_guard<std::mutex> lock(mutex_);
        
        auto it = cache_.find(key);
        if (it != cache_.end()) {
            list_.erase(it->second);
            cache_.erase(it);
        }
    }
    
    void clear() {
        std::lock_guard<std::mutex> lock(mutex_);
        list_.clear();
        cache_.clear();
    }
    
    size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return cache_.size();
    }
    
private:
    size_t capacity_;
    std::list<std::pair<Key, Value>> list_;
    std::unordered_map<Key, typename std::list<std::pair<Key, Value>>::iterator> cache_;
    mutable std::mutex mutex_;
};

using StringStringCache = LRUCache<std::string, std::string>;

} // namespace shortlink
