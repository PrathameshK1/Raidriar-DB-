#include "store.h"
#include "../utils/config.h"
#include "../utils/logger.h"
#include <fstream>
#include <filesystem>
#include <regex>
#include <random>
#include <algorithm>

namespace raidriar {

// Meyer's Singleton - thread-safe by C++11 standard
Store& Store::getInstance() {
    static Store instance;
    return instance;
}

Store::Store() : _startTime(std::chrono::system_clock::now()) {
    LOG_INFO("Store initialized");
}

// ==================== Helper Functions ====================

std::chrono::system_clock::time_point Store::calculateExpiry(std::chrono::milliseconds ttl) const {
    if (ttl == std::chrono::milliseconds::max()) {
        return std::chrono::system_clock::time_point::max();
    }
    return std::chrono::system_clock::now() + ttl;
}

bool Store::isExpired(const std::string& key) const {
    std::shared_lock<std::shared_mutex> lock(_stringsMutex);
    auto it = _strings.find(key);
    if (it != _strings.end() && it->second.hasExpiry()) {
        return std::chrono::system_clock::now() >= it->second.expiry;
    }
    return false;
}

void Store::removeIfExpired(const std::string& key) {
    if (isExpired(key)) {
        std::unique_lock<std::shared_mutex> lock(_stringsMutex);
        auto it = _strings.find(key);
        if (it != _strings.end() && it->second.hasExpiry() && 
            std::chrono::system_clock::now() >= it->second.expiry) {
            _strings.erase(it);
            _evictedKeys++;
        }
    }
}

// ==================== String Operations ====================

void Store::set(const std::string& key, const std::string& value, 
                std::chrono::milliseconds ttl) {
    auto expiry = calculateExpiry(ttl);
    
    std::unique_lock<std::shared_mutex> lock(_stringsMutex);
    _strings[key] = {value, expiry};
    
    if (ttl != std::chrono::milliseconds::max()) {
        std::lock_guard<std::mutex> expiryLock(_expiryMutex);
        _expiryIndex.emplace(expiry, key);
    }
}

void Store::setEx(const std::string& key, const std::string& value, 
                  std::chrono::seconds ttl) {
    set(key, value, std::chrono::duration_cast<std::chrono::milliseconds>(ttl));
}

void Store::setPx(const std::string& key, const std::string& value, 
                  std::chrono::milliseconds ttl) {
    set(key, value, ttl);
}

bool Store::get(const std::string& key, std::string& value) {
    removeIfExpired(key);
    
    std::shared_lock<std::shared_mutex> lock(_stringsMutex);
    auto it = _strings.find(key);
    if (it != _strings.end()) {
        if (!it->second.hasExpiry() || std::chrono::system_clock::now() < it->second.expiry) {
            value = it->second.value;
            return true;
        }
    }
    return false;
}

int64_t Store::incr(const std::string& key, int64_t delta) {
    return incrBy(key, delta);
}

int64_t Store::decr(const std::string& key, int64_t delta) {
    return incrBy(key, -delta);
}

int64_t Store::incrBy(const std::string& key, int64_t delta) {
    std::unique_lock<std::shared_mutex> lock(_stringsMutex);
    
    auto it = _strings.find(key);
    if (it != _strings.end()) {
        if (it->second.hasExpiry() && std::chrono::system_clock::now() >= it->second.expiry) {
            _strings.erase(it);
            it = _strings.end();
        }
    }
    
    int64_t current = 0;
    if (it != _strings.end()) {
        try {
            current = std::stoll(it->second.value);
        } catch (const std::exception&) {
            throw std::runtime_error("ERR value is not an integer or out of range");
        }
    }
    
    int64_t newValue = current + delta;
    _strings[key] = {std::to_string(newValue), std::chrono::system_clock::time_point::max()};
    return newValue;
}

bool Store::setNx(const std::string& key, const std::string& value) {
    removeIfExpired(key);
    
    std::unique_lock<std::shared_mutex> lock(_stringsMutex);
    if (_strings.find(key) != _strings.end()) {
        return false;
    }
    _strings[key] = {value, std::chrono::system_clock::time_point::max()};
    return true;
}

std::string Store::getSet(const std::string& key, const std::string& value) {
    std::unique_lock<std::shared_mutex> lock(_stringsMutex);
    
    std::string oldValue;
    auto it = _strings.find(key);
    if (it != _strings.end()) {
        oldValue = it->second.value;
    }
    
    _strings[key] = {value, std::chrono::system_clock::time_point::max()};
    return oldValue;
}

size_t Store::append(const std::string& key, const std::string& value) {
    std::unique_lock<std::shared_mutex> lock(_stringsMutex);
    
    auto it = _strings.find(key);
    if (it == _strings.end()) {
        _strings[key] = {value, std::chrono::system_clock::time_point::max()};
        return value.size();
    }
    
    it->second.value += value;
    return it->second.value.size();
}

size_t Store::strlen(const std::string& key) {
    removeIfExpired(key);
    
    std::shared_lock<std::shared_mutex> lock(_stringsMutex);
    auto it = _strings.find(key);
    if (it != _strings.end()) {
        return it->second.value.size();
    }
    return 0;
}

// ==================== List Operations ====================

size_t Store::lpush(const std::string& key, const std::vector<std::string>& values) {
    std::unique_lock<std::shared_mutex> lock(_listsMutex);
    
    auto& list = _lists[key];
    for (const auto& val : values) {
        list.push_front(val);
    }
    return list.size();
}

size_t Store::rpush(const std::string& key, const std::vector<std::string>& values) {
    std::unique_lock<std::shared_mutex> lock(_listsMutex);
    
    auto& list = _lists[key];
    for (const auto& val : values) {
        list.push_back(val);
    }
    return list.size();
}

std::string Store::lpop(const std::string& key) {
    std::unique_lock<std::shared_mutex> lock(_listsMutex);
    
    auto it = _lists.find(key);
    if (it == _lists.end() || it->second.empty()) {
        return "";
    }
    
    std::string value = it->second.front();
    it->second.pop_front();
    
    if (it->second.empty()) {
        _lists.erase(it);
    }
    
    return value;
}

std::string Store::rpop(const std::string& key) {
    std::unique_lock<std::shared_mutex> lock(_listsMutex);
    
    auto it = _lists.find(key);
    if (it == _lists.end() || it->second.empty()) {
        return "";
    }
    
    std::string value = it->second.back();
    it->second.pop_back();
    
    if (it->second.empty()) {
        _lists.erase(it);
    }
    
    return value;
}

std::vector<std::string> Store::lrange(const std::string& key, int64_t start, int64_t stop) {
    std::shared_lock<std::shared_mutex> lock(_listsMutex);
    
    auto it = _lists.find(key);
    if (it == _lists.end()) {
        return {};
    }
    
    const auto& list = it->second;
    int64_t size = static_cast<int64_t>(list.size());
    
    // Handle negative indices
    if (start < 0) start = std::max(int64_t(0), size + start);
    if (stop < 0) stop = size + stop;
    
    // Bounds checking
    if (start >= size || start > stop) {
        return {};
    }
    stop = std::min(stop, size - 1);
    
    std::vector<std::string> result;
    result.reserve(stop - start + 1);
    for (int64_t i = start; i <= stop; ++i) {
        result.push_back(list[i]);
    }
    return result;
}

size_t Store::llen(const std::string& key) {
    std::shared_lock<std::shared_mutex> lock(_listsMutex);
    
    auto it = _lists.find(key);
    return it != _lists.end() ? it->second.size() : 0;
}

bool Store::lset(const std::string& key, int64_t index, const std::string& value) {
    std::unique_lock<std::shared_mutex> lock(_listsMutex);
    
    auto it = _lists.find(key);
    if (it == _lists.end()) {
        return false;
    }
    
    int64_t size = static_cast<int64_t>(it->second.size());
    if (index < 0) index = size + index;
    
    if (index < 0 || index >= size) {
        return false;
    }
    
    it->second[index] = value;
    return true;
}

std::string Store::lindex(const std::string& key, int64_t index) {
    std::shared_lock<std::shared_mutex> lock(_listsMutex);
    
    auto it = _lists.find(key);
    if (it == _lists.end()) {
        return "";
    }
    
    int64_t size = static_cast<int64_t>(it->second.size());
    if (index < 0) index = size + index;
    
    if (index < 0 || index >= size) {
        return "";
    }
    
    return it->second[index];
}

size_t Store::lrem(const std::string& key, int64_t count, const std::string& value) {
    std::unique_lock<std::shared_mutex> lock(_listsMutex);
    
    auto it = _lists.find(key);
    if (it == _lists.end()) {
        return 0;
    }
    
    auto& list = it->second;
    size_t removed = 0;
    
    if (count == 0) {
        // Remove all occurrences
        auto newEnd = std::remove(list.begin(), list.end(), value);
        removed = std::distance(newEnd, list.end());
        list.erase(newEnd, list.end());
    } else if (count > 0) {
        // Remove first N occurrences
        for (auto iter = list.begin(); iter != list.end() && removed < static_cast<size_t>(count);) {
            if (*iter == value) {
                iter = list.erase(iter);
                ++removed;
            } else {
                ++iter;
            }
        }
    } else {
        // Remove last N occurrences (from tail)
        count = -count;
        for (auto iter = list.rbegin(); iter != list.rend() && removed < static_cast<size_t>(count);) {
            if (*iter == value) {
                iter = decltype(iter)(list.erase(std::next(iter).base()));
                ++removed;
            } else {
                ++iter;
            }
        }
    }
    
    if (list.empty()) {
        _lists.erase(it);
    }
    
    return removed;
}

// ==================== Hash Operations ====================

bool Store::hset(const std::string& key, const std::string& field, const std::string& value) {
    std::unique_lock<std::shared_mutex> lock(_hashesMutex);
    
    auto& hash = _hashes[key];
    bool isNew = hash.find(field) == hash.end();
    hash[field] = value;
    return isNew;
}

bool Store::hget(const std::string& key, const std::string& field, std::string& value) {
    std::shared_lock<std::shared_mutex> lock(_hashesMutex);
    
    auto it = _hashes.find(key);
    if (it == _hashes.end()) {
        return false;
    }
    
    auto fieldIt = it->second.find(field);
    if (fieldIt == it->second.end()) {
        return false;
    }
    
    value = fieldIt->second;
    return true;
}

bool Store::hdel(const std::string& key, const std::string& field) {
    std::unique_lock<std::shared_mutex> lock(_hashesMutex);
    
    auto it = _hashes.find(key);
    if (it == _hashes.end()) {
        return false;
    }
    
    bool deleted = it->second.erase(field) > 0;
    
    if (it->second.empty()) {
        _hashes.erase(it);
    }
    
    return deleted;
}

bool Store::hexists(const std::string& key, const std::string& field) {
    std::shared_lock<std::shared_mutex> lock(_hashesMutex);
    
    auto it = _hashes.find(key);
    if (it == _hashes.end()) {
        return false;
    }
    
    return it->second.find(field) != it->second.end();
}

std::vector<std::pair<std::string, std::string>> Store::hgetall(const std::string& key) {
    std::shared_lock<std::shared_mutex> lock(_hashesMutex);
    
    auto it = _hashes.find(key);
    if (it == _hashes.end()) {
        return {};
    }
    
    std::vector<std::pair<std::string, std::string>> result;
    result.reserve(it->second.size());
    for (const auto& [field, value] : it->second) {
        result.emplace_back(field, value);
    }
    return result;
}

std::vector<std::string> Store::hkeys(const std::string& key) {
    std::shared_lock<std::shared_mutex> lock(_hashesMutex);
    
    auto it = _hashes.find(key);
    if (it == _hashes.end()) {
        return {};
    }
    
    std::vector<std::string> result;
    result.reserve(it->second.size());
    for (const auto& [field, _] : it->second) {
        result.push_back(field);
    }
    return result;
}

std::vector<std::string> Store::hvals(const std::string& key) {
    std::shared_lock<std::shared_mutex> lock(_hashesMutex);
    
    auto it = _hashes.find(key);
    if (it == _hashes.end()) {
        return {};
    }
    
    std::vector<std::string> result;
    result.reserve(it->second.size());
    for (const auto& [_, value] : it->second) {
        result.push_back(value);
    }
    return result;
}

size_t Store::hlen(const std::string& key) {
    std::shared_lock<std::shared_mutex> lock(_hashesMutex);
    
    auto it = _hashes.find(key);
    return it != _hashes.end() ? it->second.size() : 0;
}

int64_t Store::hincrby(const std::string& key, const std::string& field, int64_t delta) {
    std::unique_lock<std::shared_mutex> lock(_hashesMutex);
    
    auto& hash = _hashes[key];
    int64_t current = 0;
    
    auto it = hash.find(field);
    if (it != hash.end()) {
        try {
            current = std::stoll(it->second);
        } catch (const std::exception&) {
            throw std::runtime_error("ERR hash value is not an integer");
        }
    }
    
    int64_t newValue = current + delta;
    hash[field] = std::to_string(newValue);
    return newValue;
}

size_t Store::hmset(const std::string& key, const std::vector<std::pair<std::string, std::string>>& fields) {
    std::unique_lock<std::shared_mutex> lock(_hashesMutex);
    
    auto& hash = _hashes[key];
    for (const auto& [field, value] : fields) {
        hash[field] = value;
    }
    return fields.size();
}

// ==================== Set Operations ====================

size_t Store::sadd(const std::string& key, const std::vector<std::string>& members) {
    std::unique_lock<std::shared_mutex> lock(_setsMutex);
    
    auto& set = _sets[key];
    size_t added = 0;
    for (const auto& member : members) {
        if (set.insert(member).second) {
            ++added;
        }
    }
    return added;
}

size_t Store::srem(const std::string& key, const std::vector<std::string>& members) {
    std::unique_lock<std::shared_mutex> lock(_setsMutex);
    
    auto it = _sets.find(key);
    if (it == _sets.end()) {
        return 0;
    }
    
    size_t removed = 0;
    for (const auto& member : members) {
        removed += it->second.erase(member);
    }
    
    if (it->second.empty()) {
        _sets.erase(it);
    }
    
    return removed;
}

bool Store::sismember(const std::string& key, const std::string& member) {
    std::shared_lock<std::shared_mutex> lock(_setsMutex);
    
    auto it = _sets.find(key);
    if (it == _sets.end()) {
        return false;
    }
    
    return it->second.find(member) != it->second.end();
}

std::vector<std::string> Store::smembers(const std::string& key) {
    std::shared_lock<std::shared_mutex> lock(_setsMutex);
    
    auto it = _sets.find(key);
    if (it == _sets.end()) {
        return {};
    }
    
    return std::vector<std::string>(it->second.begin(), it->second.end());
}

size_t Store::scard(const std::string& key) {
    std::shared_lock<std::shared_mutex> lock(_setsMutex);
    
    auto it = _sets.find(key);
    return it != _sets.end() ? it->second.size() : 0;
}

std::string Store::spop(const std::string& key) {
    std::unique_lock<std::shared_mutex> lock(_setsMutex);
    
    auto it = _sets.find(key);
    if (it == _sets.end() || it->second.empty()) {
        return "";
    }
    
    // Get random element
    auto randomIt = it->second.begin();
    std::string value = *randomIt;
    it->second.erase(randomIt);
    
    if (it->second.empty()) {
        _sets.erase(it);
    }
    
    return value;
}

std::vector<std::string> Store::sinter(const std::vector<std::string>& keys) {
    std::shared_lock<std::shared_mutex> lock(_setsMutex);
    
    if (keys.empty()) return {};
    
    auto firstIt = _sets.find(keys[0]);
    if (firstIt == _sets.end()) return {};
    
    std::unordered_set<std::string> result = firstIt->second;
    
    for (size_t i = 1; i < keys.size(); ++i) {
        auto it = _sets.find(keys[i]);
        if (it == _sets.end()) return {};
        
        std::unordered_set<std::string> intersection;
        for (const auto& member : result) {
            if (it->second.find(member) != it->second.end()) {
                intersection.insert(member);
            }
        }
        result = std::move(intersection);
    }
    
    return std::vector<std::string>(result.begin(), result.end());
}

std::vector<std::string> Store::sunion(const std::vector<std::string>& keys) {
    std::shared_lock<std::shared_mutex> lock(_setsMutex);
    
    std::unordered_set<std::string> result;
    
    for (const auto& key : keys) {
        auto it = _sets.find(key);
        if (it != _sets.end()) {
            result.insert(it->second.begin(), it->second.end());
        }
    }
    
    return std::vector<std::string>(result.begin(), result.end());
}

std::vector<std::string> Store::sdiff(const std::vector<std::string>& keys) {
    std::shared_lock<std::shared_mutex> lock(_setsMutex);
    
    if (keys.empty()) return {};
    
    auto firstIt = _sets.find(keys[0]);
    if (firstIt == _sets.end()) return {};
    
    std::unordered_set<std::string> result = firstIt->second;
    
    for (size_t i = 1; i < keys.size(); ++i) {
        auto it = _sets.find(keys[i]);
        if (it != _sets.end()) {
            for (const auto& member : it->second) {
                result.erase(member);
            }
        }
    }
    
    return std::vector<std::string>(result.begin(), result.end());
}

// ==================== Key Operations ====================

bool Store::exists(const std::string& key) {
    removeIfExpired(key);
    
    {
        std::shared_lock<std::shared_mutex> lock(_stringsMutex);
        if (_strings.find(key) != _strings.end()) return true;
    }
    {
        std::shared_lock<std::shared_mutex> lock(_listsMutex);
        if (_lists.find(key) != _lists.end()) return true;
    }
    {
        std::shared_lock<std::shared_mutex> lock(_hashesMutex);
        if (_hashes.find(key) != _hashes.end()) return true;
    }
    {
        std::shared_lock<std::shared_mutex> lock(_setsMutex);
        if (_sets.find(key) != _sets.end()) return true;
    }
    return false;
}

size_t Store::del(const std::vector<std::string>& keys) {
    size_t deleted = 0;
    
    for (const auto& key : keys) {
        bool found = false;
        
        {
            std::unique_lock<std::shared_mutex> lock(_stringsMutex);
            if (_strings.erase(key) > 0) found = true;
        }
        if (!found) {
            std::unique_lock<std::shared_mutex> lock(_listsMutex);
            if (_lists.erase(key) > 0) found = true;
        }
        if (!found) {
            std::unique_lock<std::shared_mutex> lock(_hashesMutex);
            if (_hashes.erase(key) > 0) found = true;
        }
        if (!found) {
            std::unique_lock<std::shared_mutex> lock(_setsMutex);
            if (_sets.erase(key) > 0) found = true;
        }
        
        if (found) ++deleted;
    }
    
    return deleted;
}

bool Store::expire(const std::string& key, std::chrono::seconds ttl) {
    return pexpire(key, std::chrono::duration_cast<std::chrono::milliseconds>(ttl));
}

bool Store::pexpire(const std::string& key, std::chrono::milliseconds ttl) {
    auto expiry = std::chrono::system_clock::now() + ttl;
    return expireAt(key, expiry);
}

bool Store::expireAt(const std::string& key, std::chrono::system_clock::time_point expiry) {
    std::unique_lock<std::shared_mutex> lock(_stringsMutex);
    
    auto it = _strings.find(key);
    if (it == _strings.end()) {
        return false;
    }
    
    it->second.expiry = expiry;
    
    std::lock_guard<std::mutex> expiryLock(_expiryMutex);
    _expiryIndex.emplace(expiry, key);
    
    return true;
}

int64_t Store::ttl(const std::string& key) {
    auto pttlMs = pttl(key);
    if (pttlMs < 0) return pttlMs;
    return pttlMs / 1000;
}

int64_t Store::pttl(const std::string& key) {
    std::shared_lock<std::shared_mutex> lock(_stringsMutex);
    
    auto it = _strings.find(key);
    if (it == _strings.end()) {
        return -2; // Key doesn't exist
    }
    
    if (!it->second.hasExpiry()) {
        return -1; // No expiry
    }
    
    auto now = std::chrono::system_clock::now();
    if (now >= it->second.expiry) {
        return -2; // Expired
    }
    
    auto remaining = std::chrono::duration_cast<std::chrono::milliseconds>(
        it->second.expiry - now);
    return remaining.count();
}

bool Store::persist(const std::string& key) {
    std::unique_lock<std::shared_mutex> lock(_stringsMutex);
    
    auto it = _strings.find(key);
    if (it == _strings.end()) {
        return false;
    }
    
    if (!it->second.hasExpiry()) {
        return false;
    }
    
    it->second.expiry = std::chrono::system_clock::time_point::max();
    return true;
}

std::string Store::type(const std::string& key) {
    removeIfExpired(key);
    
    {
        std::shared_lock<std::shared_mutex> lock(_stringsMutex);
        if (_strings.find(key) != _strings.end()) return "string";
    }
    {
        std::shared_lock<std::shared_mutex> lock(_listsMutex);
        if (_lists.find(key) != _lists.end()) return "list";
    }
    {
        std::shared_lock<std::shared_mutex> lock(_hashesMutex);
        if (_hashes.find(key) != _hashes.end()) return "hash";
    }
    {
        std::shared_lock<std::shared_mutex> lock(_setsMutex);
        if (_sets.find(key) != _sets.end()) return "set";
    }
    return "none";
}

bool Store::rename(const std::string& oldKey, const std::string& newKey) {
    if (oldKey == newKey) return true;
    
    // Try strings first
    {
        std::unique_lock<std::shared_mutex> lock(_stringsMutex);
        auto it = _strings.find(oldKey);
        if (it != _strings.end()) {
            _strings[newKey] = std::move(it->second);
            _strings.erase(it);
            return true;
        }
    }
    
    // Try lists
    {
        std::unique_lock<std::shared_mutex> lock(_listsMutex);
        auto it = _lists.find(oldKey);
        if (it != _lists.end()) {
            _lists[newKey] = std::move(it->second);
            _lists.erase(it);
            return true;
        }
    }
    
    // Try hashes
    {
        std::unique_lock<std::shared_mutex> lock(_hashesMutex);
        auto it = _hashes.find(oldKey);
        if (it != _hashes.end()) {
            _hashes[newKey] = std::move(it->second);
            _hashes.erase(it);
            return true;
        }
    }
    
    // Try sets
    {
        std::unique_lock<std::shared_mutex> lock(_setsMutex);
        auto it = _sets.find(oldKey);
        if (it != _sets.end()) {
            _sets[newKey] = std::move(it->second);
            _sets.erase(it);
            return true;
        }
    }
    
    return false;
}

bool Store::renameNx(const std::string& oldKey, const std::string& newKey) {
    if (exists(newKey)) {
        return false;
    }
    return rename(oldKey, newKey);
}

std::vector<std::string> Store::keys(const std::string& pattern) {
    std::vector<std::string> result;
    
    // Convert glob pattern to regex
    std::string regexPattern;
    for (char c : pattern) {
        switch (c) {
            case '*': regexPattern += ".*"; break;
            case '?': regexPattern += "."; break;
            case '.': case '[': case ']': case '(': case ')':
            case '{': case '}': case '\\': case '^': case '$':
            case '+': case '|':
                regexPattern += '\\';
                regexPattern += c;
                break;
            default:
                regexPattern += c;
        }
    }
    
    std::regex re(regexPattern);
    
    auto addMatchingKeys = [&](const auto& container, auto& mutex) {
        std::shared_lock<std::shared_mutex> lock(mutex);
        for (const auto& [key, _] : container) {
            if (std::regex_match(key, re)) {
                result.push_back(key);
            }
        }
    };
    
    addMatchingKeys(_strings, _stringsMutex);
    addMatchingKeys(_lists, _listsMutex);
    addMatchingKeys(_hashes, _hashesMutex);
    addMatchingKeys(_sets, _setsMutex);
    
    return result;
}

// ==================== Database Operations ====================

void Store::clear() {
    {
        std::unique_lock<std::shared_mutex> lock(_stringsMutex);
        _strings.clear();
    }
    {
        std::unique_lock<std::shared_mutex> lock(_listsMutex);
        _lists.clear();
    }
    {
        std::unique_lock<std::shared_mutex> lock(_hashesMutex);
        _hashes.clear();
    }
    {
        std::unique_lock<std::shared_mutex> lock(_setsMutex);
        _sets.clear();
    }
    {
        std::lock_guard<std::mutex> lock(_expiryMutex);
        _expiryIndex.clear();
    }
    
    LOG_INFO("Database cleared");
}

size_t Store::dbsize() {
    size_t size = 0;
    
    {
        std::shared_lock<std::shared_mutex> lock(_stringsMutex);
        size += _strings.size();
    }
    {
        std::shared_lock<std::shared_mutex> lock(_listsMutex);
        size += _lists.size();
    }
    {
        std::shared_lock<std::shared_mutex> lock(_hashesMutex);
        size += _hashes.size();
    }
    {
        std::shared_lock<std::shared_mutex> lock(_setsMutex);
        size += _sets.size();
    }
    
    return size;
}

bool Store::dump() {
    try {
        nlohmann::json json;
        
        // Serialize strings with expiry
        {
            std::shared_lock<std::shared_mutex> lock(_stringsMutex);
            nlohmann::json stringsJson;
            for (const auto& [key, entry] : _strings) {
                auto expiryMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                    entry.expiry.time_since_epoch()).count();
                stringsJson[key] = {{"value", entry.value}, {"expiry", expiryMs}};
            }
            json["strings"] = stringsJson;
        }
        
        // Serialize lists
        {
            std::shared_lock<std::shared_mutex> lock(_listsMutex);
            nlohmann::json listsJson;
            for (const auto& [key, list] : _lists) {
                listsJson[key] = std::vector<std::string>(list.begin(), list.end());
            }
            json["lists"] = listsJson;
        }
        
        // Serialize hashes
        {
            std::shared_lock<std::shared_mutex> lock(_hashesMutex);
            json["hashes"] = _hashes;
        }
        
        // Serialize sets
        {
            std::shared_lock<std::shared_mutex> lock(_setsMutex);
            nlohmann::json setsJson;
            for (const auto& [key, set] : _sets) {
                setsJson[key] = std::vector<std::string>(set.begin(), set.end());
            }
            json["sets"] = setsJson;
        }
        
        // Write to file
        std::filesystem::path dataDir = std::filesystem::current_path() / "data";
        if (!std::filesystem::exists(dataDir)) {
            std::filesystem::create_directories(dataDir);
        }
        
        std::filesystem::path statePath = dataDir / GlobalConfig.statefile;
        std::ofstream file(statePath);
        file << json.dump(2) << std::endl;
        
        LOG_INFO("Database saved to ", statePath.string());
        return true;
        
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to save database: ", e.what());
        return false;
    }
}

bool Store::restore() {
    try {
        std::filesystem::path statePath = std::filesystem::current_path() / "data" / GlobalConfig.statefile;
        
        if (!std::filesystem::exists(statePath)) {
            LOG_INFO("No state file found at ", statePath.string());
            return false;
        }
        
        std::ifstream file(statePath);
        nlohmann::json json = nlohmann::json::parse(file);
        
        // Restore strings
        if (json.contains("strings")) {
            std::unique_lock<std::shared_mutex> lock(_stringsMutex);
            for (auto& [key, entry] : json["strings"].items()) {
                StringEntry se;
                se.value = entry["value"].get<std::string>();
                auto expiryMs = entry["expiry"].get<int64_t>();
                se.expiry = std::chrono::system_clock::time_point(
                    std::chrono::milliseconds(expiryMs));
                _strings[key] = se;
            }
        }
        
        // Restore lists
        if (json.contains("lists")) {
            std::unique_lock<std::shared_mutex> lock(_listsMutex);
            for (auto& [key, list] : json["lists"].items()) {
                std::deque<std::string> dq;
                for (const auto& item : list) {
                    dq.push_back(item.get<std::string>());
                }
                _lists[key] = dq;
            }
        }
        
        // Restore hashes
        if (json.contains("hashes")) {
            std::unique_lock<std::shared_mutex> lock(_hashesMutex);
            _hashes = json["hashes"].get<std::unordered_map<std::string, 
                std::unordered_map<std::string, std::string>>>();
        }
        
        // Restore sets
        if (json.contains("sets")) {
            std::unique_lock<std::shared_mutex> lock(_setsMutex);
            for (auto& [key, set] : json["sets"].items()) {
                std::unordered_set<std::string> s;
                for (const auto& item : set) {
                    s.insert(item.get<std::string>());
                }
                _sets[key] = s;
            }
        }
        
        LOG_INFO("Database restored from ", statePath.string(), 
                 " (", dbsize(), " keys)");
        return true;
        
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to restore database: ", e.what());
        return false;
    }
}

// ==================== Expiry Management ====================

void Store::runExpiryEviction() {
    auto now = std::chrono::system_clock::now();
    std::vector<std::string> keysToDelete;
    
    {
        std::lock_guard<std::mutex> lock(_expiryMutex);
        
        auto it = _expiryIndex.begin();
        while (it != _expiryIndex.end() && it->first <= now) {
            keysToDelete.push_back(it->second);
            it = _expiryIndex.erase(it);
        }
    }
    
    if (!keysToDelete.empty()) {
        del(keysToDelete);
        _evictedKeys += keysToDelete.size();
        LOG_DEBUG("Evicted ", keysToDelete.size(), " expired keys");
    }
}

size_t Store::getExpiredKeysCount() const {
    return _evictedKeys.load();
}

// ==================== Statistics ====================

Store::Stats Store::getStats() const {
    Stats stats;
    stats.startTime = _startTime;
    stats.evictedKeys = _evictedKeys.load();
    
    {
        std::shared_lock<std::shared_mutex> lock(_stringsMutex);
        stats.stringKeys = _strings.size();
        stats.totalItems += stats.stringKeys;
    }
    {
        std::shared_lock<std::shared_mutex> lock(_listsMutex);
        stats.listKeys = _lists.size();
        for (const auto& [_, list] : _lists) {
            stats.totalItems += list.size();
        }
    }
    {
        std::shared_lock<std::shared_mutex> lock(_hashesMutex);
        stats.hashKeys = _hashes.size();
        for (const auto& [_, hash] : _hashes) {
            stats.totalItems += hash.size();
        }
    }
    {
        std::shared_lock<std::shared_mutex> lock(_setsMutex);
        stats.setKeys = _sets.size();
        for (const auto& [_, set] : _sets) {
            stats.totalItems += set.size();
        }
    }
    
    return stats;
}

void to_json(nlohmann::json& j, const Store::Stats& stats) {
    auto uptime = std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now() - stats.startTime).count();
    
    j = nlohmann::json{
        {"string_keys", stats.stringKeys},
        {"list_keys", stats.listKeys},
        {"hash_keys", stats.hashKeys},
        {"set_keys", stats.setKeys},
        {"total_items", stats.totalItems},
        {"evicted_keys", stats.evictedKeys},
        {"uptime_seconds", uptime}
    };
}

} // namespace raidriar
