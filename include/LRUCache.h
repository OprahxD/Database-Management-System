#pragma once

#include <string>
#include <unordered_map>
#include <list>
#include <optional>
#include <cstddef>
#include <vector>
#include <cstdint>

namespace RedisClone {

// CacheNode represents a single key-value pair.
// We removed thread locks since the architecture is now single-threaded!
struct CacheNode {
    std::string key;
    std::string value;

    CacheNode(const std::string& k, const std::string& v)
        : key(k), value(v) {}
};

class LRUCache {
public:
    explicit LRUCache(size_t capacity = 1000);

    // Sets a key-value pair. If expiresInSeconds > 0, assigns a TTL.
    void set(const std::string& key, const std::string& value, int expiresInSeconds = 0);

    // Retrieves a value by key. Returns std::nullopt if the key doesn't exist or is expired.
    std::optional<std::string> get(const std::string& key);

    // Deletes a key from the cache. Returns true if deleted.
    bool del(const std::string& key);

    // Returns the current number of items in the cache.
    size_t size() const;

    // Checks the min-heap and deletes any keys that have passed their expiration timestamp.
    // Also returns the number of milliseconds until the *next* key expires (useful for epoll timeout),
    // or -1 if the heap is empty.
    int evictExpired();

private:
    size_t capacity_;
    
    std::list<CacheNode> items_;
    std::unordered_map<std::string, std::list<CacheNode>::iterator> cache_;

    // Min-Heap to track TTLs. Stores pairs of (ExpirationTimeInMs, Key)
    // We use a vector and the std::make_heap algorithms to maintain min-heap properties.
    std::vector<std::pair<uint64_t, std::string>> ttlHeap_;

    // Helper to get current epoch time in milliseconds
    uint64_t getCurrentTimeMs() const;
};

} // namespace RedisClone
