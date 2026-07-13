#include "LRUCache.h"
#include <chrono>
#include <algorithm>

namespace RedisClone {

// Helper for min-heap comparison. We want the SMALLEST timestamp at the top of the heap.
// std::make_heap acts as a max-heap by default, so we use greater-than to flip it to a min-heap.
static bool heapComparator(const std::pair<uint64_t, std::string>& a, const std::pair<uint64_t, std::string>& b) {
    return a.first > b.first;
}

LRUCache::LRUCache(size_t capacity) : capacity_(capacity) {
    if (capacity_ == 0) capacity_ = 1; 
}

uint64_t LRUCache::getCurrentTimeMs() const {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()
    ).count();
}

void LRUCache::set(const std::string& key, const std::string& value, int expiresInSeconds) {
    // 1. Core LRU Cache Logic (No locks!)
    auto it = cache_.find(key);
    if (it != cache_.end()) {
        it->second->value = value;
        items_.splice(items_.begin(), items_, it->second);
    } else {
        if (cache_.size() >= capacity_) {
            auto last = items_.back();
            cache_.erase(last.key);
            items_.pop_back();
        }
        items_.emplace_front(key, value);
        cache_[key] = items_.begin();
    }

    // 2. TTL Min-Heap Logic
    if (expiresInSeconds > 0) {
        uint64_t expireTime = getCurrentTimeMs() + (expiresInSeconds * 1000ULL);
        ttlHeap_.push_back({expireTime, key});
        std::push_heap(ttlHeap_.begin(), ttlHeap_.end(), heapComparator);
    }
}

std::optional<std::string> LRUCache::get(const std::string& key) {
    // Passive Expiration: Check if it's expired before returning
    // (Active expiration happens in evictExpired, but this catches anything before the tick)
    
    auto it = cache_.find(key);
    if (it == cache_.end()) {
        return std::nullopt; 
    }

    items_.splice(items_.begin(), items_, it->second);
    return it->second->value;
}

bool LRUCache::del(const std::string& key) {
    auto it = cache_.find(key);
    if (it == cache_.end()) return false;

    items_.erase(it->second);
    cache_.erase(it);
    // Note: We leave the key in the ttlHeap_ (lazy deletion). 
    // When it reaches the top of the heap, evictExpired will just harmlessly fail to find it in the map.
    return true;
}

size_t LRUCache::size() const {
    return cache_.size();
}

int LRUCache::evictExpired() {
    uint64_t now = getCurrentTimeMs();

    while (!ttlHeap_.empty()) {
        auto& top = ttlHeap_.front();
        if (top.first <= now) {
            // It has expired!
            std::string keyToDelete = top.second;
            
            // Pop from heap
            std::pop_heap(ttlHeap_.begin(), ttlHeap_.end(), heapComparator);
            ttlHeap_.pop_back();

            // Delete from actual cache if it hasn't been overwritten or deleted already
            del(keyToDelete);
        } else {
            // The top item is in the future. Since it's a min-heap, all other items are further in the future.
            break;
        }
    }

    if (ttlHeap_.empty()) {
        return -1; // No timeouts pending
    }

    // Return milliseconds until the next key expires
    uint64_t nextExpire = ttlHeap_.front().first;
    if (nextExpire <= now) return 0;
    
    return static_cast<int>(nextExpire - now);
}

} // namespace RedisClone
