#pragma once

#include <unordered_map>
#include <mutex>
#include <shared_mutex>
#include <deque>
#include <ctime>
#include <climits>
#include <nlohmann/json.hpp>
#include "../utils/common.h"

#define STATEFILE "state.json"

namespace raidriar {

/**
 * Entry with value and expiry time for key-value pairs
 */
struct ValueEntry {
    std::string val;
    std::time_t expiry_epoch;
};

// JSON serialization for ValueEntry
void to_json(nlohmann::json& j, const ValueEntry& v);
void from_json(const nlohmann::json& j, ValueEntry& v);

/**
 * RedisStore is a singleton class that manages all data stored in Raidriar.
 * It provides thread-safe access to key-value and list data structures.
 */
class RedisStore {
public:
    using data_type = std::unordered_map<std::string, ValueEntry>;
    using list_type = std::unordered_map<std::string, std::deque<std::string>>;

    /**
     * Returns the singleton instance of this class.
     */
    static RedisStore& getInstance();

    /**
     * Deletes the singleton instance of this class.
     */
    static void delInstance();

    /**
     * Set a {key, {value, expiry}} in the data map.
     */
    void set(const std::string& key, const std::string& value, 
             std::time_t expiry_epoch = LONG_MAX);

    /**
     * Get the value of a key from the data map.
     * Returns false if key does not exist or is expired.
     * Expired keys are lazily removed.
     */
    bool get(const std::string& key, std::string& value) const;

    /**
     * Check if there is an entry for a key in RedisStore
     * (checks both data and list_data maps).
     */
    bool exists(const std::string& key) const;

    /**
     * Remove a key from RedisStore
     */
    int erase(const std::string& key);

    /**
     * Increment the value if it can be converted to integer.
     * Decrements if reverse = true
     */
    int64_t incr(const std::string& key, bool reverse = false);

    /**
     * Push values from left (or right if reverse = true)
     */
    int lpush(const std::string& key, const std::vector<std::string>& vals, 
              bool reverse = false);

    /**
     * Get values of key in a given range.
     * Returns empty array if key isn't present in list_data.
     */
    std::vector<std::string> lrange(const std::string& key, int start, int end);

    /**
     * Dump the in-memory state to disk
     */
    bool dump();

    /**
     * Restore the in-memory state from disk
     */
    bool restore();

    /**
     * Clear all data from RedisStore
     */
    void clear();

    /**
     * Get all keys (both string and list types)
     */
    std::vector<std::pair<std::string, std::string>> getAllKeys() const;

    /**
     * Get statistics about the store
     */
    struct Stats {
        size_t string_keys;
        size_t list_keys;
        size_t total_items;
    };
    Stats getStats() const;

    // Delete copy operations
    RedisStore(const RedisStore&) = delete;
    RedisStore& operator=(const RedisStore&) = delete;

private:
    static data_type data;
    static list_type list_data;

    RedisStore() = default;
    ~RedisStore() = default;

    static RedisStore* _Instance;
    static std::mutex _Instancemutex;

    mutable std::shared_mutex _datamutex;
    mutable std::shared_mutex _listmutex;
};

} // namespace raidriar

