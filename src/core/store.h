#pragma once

#include <string>
#include <unordered_map>
#include <unordered_set>
#include <deque>
#include <map>
#include <vector>
#include <memory>
#include <shared_mutex>
#include <mutex>
#include <atomic>
#include <chrono>
#include <nlohmann/json.hpp>

namespace raidriar {

// Forward declarations
struct ValueEntry;

/**
 * Thread-safe in-memory data store supporting multiple Redis data types.
 * Uses Meyer's Singleton pattern for thread-safe initialization.
 */
class Store {
public:
    // Singleton access
    static Store& getInstance();
    
    // Non-copyable, non-movable
    Store(const Store&) = delete;
    Store& operator=(const Store&) = delete;
    Store(Store&&) = delete;
    Store& operator=(Store&&) = delete;
    
    // ==================== String Operations ====================
    void set(const std::string& key, const std::string& value, 
             std::chrono::milliseconds ttl = std::chrono::milliseconds::max());
    
    void setEx(const std::string& key, const std::string& value, 
               std::chrono::seconds ttl);
    
    void setPx(const std::string& key, const std::string& value, 
               std::chrono::milliseconds ttl);
    
    bool get(const std::string& key, std::string& value);
    
    int64_t incr(const std::string& key, int64_t delta = 1);
    int64_t decr(const std::string& key, int64_t delta = 1);
    int64_t incrBy(const std::string& key, int64_t delta);
    
    bool setNx(const std::string& key, const std::string& value);
    std::string getSet(const std::string& key, const std::string& value);
    size_t append(const std::string& key, const std::string& value);
    size_t strlen(const std::string& key);
    
    // ==================== List Operations ====================
    size_t lpush(const std::string& key, const std::vector<std::string>& values);
    size_t rpush(const std::string& key, const std::vector<std::string>& values);
    std::string lpop(const std::string& key);
    std::string rpop(const std::string& key);
    std::vector<std::string> lrange(const std::string& key, int64_t start, int64_t stop);
    size_t llen(const std::string& key);
    bool lset(const std::string& key, int64_t index, const std::string& value);
    std::string lindex(const std::string& key, int64_t index);
    size_t lrem(const std::string& key, int64_t count, const std::string& value);
    
    // ==================== Hash Operations ====================
    bool hset(const std::string& key, const std::string& field, const std::string& value);
    bool hget(const std::string& key, const std::string& field, std::string& value);
    bool hdel(const std::string& key, const std::string& field);
    bool hexists(const std::string& key, const std::string& field);
    std::vector<std::pair<std::string, std::string>> hgetall(const std::string& key);
    std::vector<std::string> hkeys(const std::string& key);
    std::vector<std::string> hvals(const std::string& key);
    size_t hlen(const std::string& key);
    int64_t hincrby(const std::string& key, const std::string& field, int64_t delta);
    size_t hmset(const std::string& key, const std::vector<std::pair<std::string, std::string>>& fields);
    
    // ==================== Set Operations ====================
    size_t sadd(const std::string& key, const std::vector<std::string>& members);
    size_t srem(const std::string& key, const std::vector<std::string>& members);
    bool sismember(const std::string& key, const std::string& member);
    std::vector<std::string> smembers(const std::string& key);
    size_t scard(const std::string& key);
    std::string spop(const std::string& key);
    std::vector<std::string> sinter(const std::vector<std::string>& keys);
    std::vector<std::string> sunion(const std::vector<std::string>& keys);
    std::vector<std::string> sdiff(const std::vector<std::string>& keys);
    
    // ==================== Key Operations ====================
    bool exists(const std::string& key);
    size_t del(const std::vector<std::string>& keys);
    bool expire(const std::string& key, std::chrono::seconds ttl);
    bool expireAt(const std::string& key, std::chrono::system_clock::time_point expiry);
    bool pexpire(const std::string& key, std::chrono::milliseconds ttl);
    int64_t ttl(const std::string& key);  // Returns -1 if no expiry, -2 if key doesn't exist
    int64_t pttl(const std::string& key); // Returns milliseconds
    bool persist(const std::string& key); // Remove expiry
    std::string type(const std::string& key);
    bool rename(const std::string& oldKey, const std::string& newKey);
    bool renameNx(const std::string& oldKey, const std::string& newKey);
    std::vector<std::string> keys(const std::string& pattern = "*");
    
    // ==================== Database Operations ====================
    void clear();
    size_t dbsize();
    bool dump();
    bool restore();
    
    // ==================== Expiry Management ====================
    void runExpiryEviction();
    size_t getExpiredKeysCount() const;
    
    // ==================== Statistics ====================
    struct Stats {
        size_t stringKeys = 0;
        size_t listKeys = 0;
        size_t hashKeys = 0;
        size_t setKeys = 0;
        size_t totalItems = 0;
        size_t expiredKeys = 0;
        size_t evictedKeys = 0;
        std::chrono::system_clock::time_point startTime;
    };
    
    Stats getStats() const;
    
private:
    Store();
    ~Store() = default;
    
    // Check if key is expired and remove if so
    bool isExpired(const std::string& key) const;
    void removeIfExpired(const std::string& key);
    std::chrono::system_clock::time_point calculateExpiry(std::chrono::milliseconds ttl) const;
    
    // Data structures
    struct StringEntry {
        std::string value;
        std::chrono::system_clock::time_point expiry;
        
        bool hasExpiry() const {
            return expiry != std::chrono::system_clock::time_point::max();
        }
    };
    
    // Storage containers
    std::unordered_map<std::string, StringEntry> _strings;
    std::unordered_map<std::string, std::deque<std::string>> _lists;
    std::unordered_map<std::string, std::unordered_map<std::string, std::string>> _hashes;
    std::unordered_map<std::string, std::unordered_set<std::string>> _sets;
    
    // Expiry tracking (sorted by expiry time for efficient eviction)
    std::multimap<std::chrono::system_clock::time_point, std::string> _expiryIndex;
    
    // Mutexes for each data type (allows concurrent access to different types)
    mutable std::shared_mutex _stringsMutex;
    mutable std::shared_mutex _listsMutex;
    mutable std::shared_mutex _hashesMutex;
    mutable std::shared_mutex _setsMutex;
    mutable std::mutex _expiryMutex;
    
    // Statistics
    mutable std::atomic<size_t> _evictedKeys{0};
    std::chrono::system_clock::time_point _startTime;
};

// JSON serialization helpers
void to_json(nlohmann::json& j, const Store::Stats& stats);

} // namespace raidriar
