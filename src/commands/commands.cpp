#include "commands.h"
#include "../core/store.h"
#include "../utils/config.h"
#include "../utils/logger.h"
#include "../utils/thread_pool.h"
#include <climits>
#include <chrono>
#include <sstream>

namespace raidriar {

// Command registry
static std::unordered_map<std::string, redis_func_type> cmd_map = {
    // String commands
    {"set", cmd_set}, {"get", cmd_get}, {"incr", cmd_incr}, {"decr", cmd_decr},
    {"incrby", cmd_incrby}, {"decrby", cmd_decrby}, {"setnx", cmd_setnx},
    {"setex", cmd_setex}, {"psetex", cmd_psetex}, {"getset", cmd_getset},
    {"append", cmd_append}, {"strlen", cmd_strlen}, {"mget", cmd_mget}, {"mset", cmd_mset},
    
    // List commands
    {"lpush", cmd_lpush}, {"rpush", cmd_rpush}, {"lpop", cmd_lpop}, {"rpop", cmd_rpop},
    {"lrange", cmd_lrange}, {"llen", cmd_llen}, {"lset", cmd_lset},
    {"lindex", cmd_lindex}, {"lrem", cmd_lrem},
    
    // Hash commands
    {"hset", cmd_hset}, {"hget", cmd_hget}, {"hdel", cmd_hdel}, {"hexists", cmd_hexists},
    {"hgetall", cmd_hgetall}, {"hkeys", cmd_hkeys}, {"hvals", cmd_hvals},
    {"hlen", cmd_hlen}, {"hincrby", cmd_hincrby}, {"hmset", cmd_hmset}, {"hmget", cmd_hmget},
    
    // Set commands
    {"sadd", cmd_sadd}, {"srem", cmd_srem}, {"sismember", cmd_sismember},
    {"smembers", cmd_smembers}, {"scard", cmd_scard}, {"spop", cmd_spop},
    {"sinter", cmd_sinter}, {"sunion", cmd_sunion}, {"sdiff", cmd_sdiff},
    
    // Key commands
    {"del", cmd_del}, {"exists", cmd_exists}, {"expire", cmd_expire},
    {"expireat", cmd_expireat}, {"pexpire", cmd_pexpire}, {"pexpireat", cmd_pexpireat},
    {"ttl", cmd_ttl}, {"pttl", cmd_pttl}, {"persist", cmd_persist},
    {"type", cmd_type}, {"rename", cmd_rename}, {"renamenx", cmd_renamenx}, {"keys", cmd_keys},
    
    // Server commands
    {"ping", cmd_ping}, {"echo", cmd_echo}, {"save", cmd_save}, {"bgsave", cmd_bgsave},
    {"dbsize", cmd_dbsize}, {"flushdb", cmd_flushdb}, {"flushall", cmd_flushall},
    {"info", cmd_info}, {"config", cmd_config}, {"time", cmd_time},
    {"debug", cmd_debug}, {"client", cmd_client},
};

redis_func_type get_redis_func(const std::string& cmd_name) {
    auto it = cmd_map.find(cmd_name);
    if (it != cmd_map.end()) {
        return it->second;
    }
    return nullptr;
}

bool command_exists(const std::string& cmd_name) {
    return cmd_map.find(cmd_name) != cmd_map.end();
}

std::vector<std::string> get_all_commands() {
    std::vector<std::string> commands;
    commands.reserve(cmd_map.size());
    for (const auto& [name, _] : cmd_map) {
        commands.push_back(name);
    }
    return commands;
}

// ==================== String Commands ====================

cmd_ret_type cmd_set(const std::vector<std::string>& req) {
    if (req.size() < 3) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'set' command");
    }
    
    std::chrono::milliseconds ttl = std::chrono::milliseconds::max();
    bool nx = false, xx = false;
    
    for (size_t i = 3; i < req.size(); ++i) {
        std::string opt = to_lower(req[i]);
        
        if (opt == "ex" && i + 1 < req.size()) {
            try {
                ttl = std::chrono::seconds(std::stoll(req[++i]));
            } catch (...) {
                return std::make_unique<Error>("ERR value is not an integer or out of range");
            }
        } else if (opt == "px" && i + 1 < req.size()) {
            try {
                ttl = std::chrono::milliseconds(std::stoll(req[++i]));
            } catch (...) {
                return std::make_unique<Error>("ERR value is not an integer or out of range");
            }
        } else if (opt == "exat" && i + 1 < req.size()) {
            try {
                auto expiry = std::chrono::system_clock::time_point(
                    std::chrono::seconds(std::stoll(req[++i])));
                ttl = std::chrono::duration_cast<std::chrono::milliseconds>(
                    expiry - std::chrono::system_clock::now());
            } catch (...) {
                return std::make_unique<Error>("ERR value is not an integer or out of range");
            }
        } else if (opt == "pxat" && i + 1 < req.size()) {
            try {
                auto expiry = std::chrono::system_clock::time_point(
                    std::chrono::milliseconds(std::stoll(req[++i])));
                ttl = std::chrono::duration_cast<std::chrono::milliseconds>(
                    expiry - std::chrono::system_clock::now());
            } catch (...) {
                return std::make_unique<Error>("ERR value is not an integer or out of range");
            }
        } else if (opt == "nx") {
            nx = true;
        } else if (opt == "xx") {
            xx = true;
        } else {
            return std::make_unique<Error>("ERR syntax error");
        }
    }
    
    if (nx && xx) {
        return std::make_unique<Error>("ERR XX and NX options at the same time are not compatible");
    }
    
    auto& store = Store::getInstance();
    
    if (nx) {
        if (!store.setNx(req[1], req[2])) {
            return std::make_unique<NullString>();
        }
    } else if (xx) {
        if (!store.exists(req[1])) {
            return std::make_unique<NullString>();
        }
        store.set(req[1], req[2], ttl);
    } else {
        store.set(req[1], req[2], ttl);
    }
    
    return std::make_unique<SimpleString>("OK");
}

cmd_ret_type cmd_get(const std::vector<std::string>& req) {
    if (req.size() != 2) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'get' command");
    }
    
    std::string value;
    if (Store::getInstance().get(req[1], value)) {
        return std::make_unique<BulkString>(value);
    }
    return std::make_unique<NullString>();
}

cmd_ret_type cmd_incr(const std::vector<std::string>& req) {
    if (req.size() != 2) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'incr' command");
    }
    
    try {
        int64_t result = Store::getInstance().incr(req[1]);
        return std::make_unique<Integer>(result);
    } catch (const std::exception& e) {
        return std::make_unique<Error>(e.what());
    }
}

cmd_ret_type cmd_decr(const std::vector<std::string>& req) {
    if (req.size() != 2) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'decr' command");
    }
    
    try {
        int64_t result = Store::getInstance().decr(req[1]);
        return std::make_unique<Integer>(result);
    } catch (const std::exception& e) {
        return std::make_unique<Error>(e.what());
    }
}

cmd_ret_type cmd_incrby(const std::vector<std::string>& req) {
    if (req.size() != 3) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'incrby' command");
    }
    
    try {
        int64_t delta = std::stoll(req[2]);
        int64_t result = Store::getInstance().incrBy(req[1], delta);
        return std::make_unique<Integer>(result);
    } catch (const std::exception& e) {
        return std::make_unique<Error>("ERR value is not an integer or out of range");
    }
}

cmd_ret_type cmd_decrby(const std::vector<std::string>& req) {
    if (req.size() != 3) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'decrby' command");
    }
    
    try {
        int64_t delta = std::stoll(req[2]);
        int64_t result = Store::getInstance().incrBy(req[1], -delta);
        return std::make_unique<Integer>(result);
    } catch (const std::exception& e) {
        return std::make_unique<Error>("ERR value is not an integer or out of range");
    }
}

cmd_ret_type cmd_setnx(const std::vector<std::string>& req) {
    if (req.size() != 3) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'setnx' command");
    }
    
    bool set = Store::getInstance().setNx(req[1], req[2]);
    return std::make_unique<Integer>(set ? 1 : 0);
}

cmd_ret_type cmd_setex(const std::vector<std::string>& req) {
    if (req.size() != 4) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'setex' command");
    }
    
    try {
        int64_t seconds = std::stoll(req[2]);
        Store::getInstance().setEx(req[1], req[3], std::chrono::seconds(seconds));
        return std::make_unique<SimpleString>("OK");
    } catch (...) {
        return std::make_unique<Error>("ERR value is not an integer or out of range");
    }
}

cmd_ret_type cmd_psetex(const std::vector<std::string>& req) {
    if (req.size() != 4) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'psetex' command");
    }
    
    try {
        int64_t ms = std::stoll(req[2]);
        Store::getInstance().setPx(req[1], req[3], std::chrono::milliseconds(ms));
        return std::make_unique<SimpleString>("OK");
    } catch (...) {
        return std::make_unique<Error>("ERR value is not an integer or out of range");
    }
}

cmd_ret_type cmd_getset(const std::vector<std::string>& req) {
    if (req.size() != 3) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'getset' command");
    }
    
    std::string oldValue = Store::getInstance().getSet(req[1], req[2]);
    if (oldValue.empty()) {
        return std::make_unique<NullString>();
    }
    return std::make_unique<BulkString>(oldValue);
}

cmd_ret_type cmd_append(const std::vector<std::string>& req) {
    if (req.size() != 3) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'append' command");
    }
    
    size_t len = Store::getInstance().append(req[1], req[2]);
    return std::make_unique<Integer>(static_cast<int64_t>(len));
}

cmd_ret_type cmd_strlen(const std::vector<std::string>& req) {
    if (req.size() != 2) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'strlen' command");
    }
    
    size_t len = Store::getInstance().strlen(req[1]);
    return std::make_unique<Integer>(static_cast<int64_t>(len));
}

cmd_ret_type cmd_mget(const std::vector<std::string>& req) {
    if (req.size() < 2) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'mget' command");
    }
    
    auto arr = std::make_unique<Array>();
    auto& store = Store::getInstance();
    
    for (size_t i = 1; i < req.size(); ++i) {
        std::string value;
        if (store.get(req[i], value)) {
            arr->add_element(std::make_unique<BulkString>(value));
        } else {
            arr->add_element(std::make_unique<NullString>());
        }
    }
    
    return arr;
}

cmd_ret_type cmd_mset(const std::vector<std::string>& req) {
    if (req.size() < 3 || (req.size() - 1) % 2 != 0) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'mset' command");
    }
    
    auto& store = Store::getInstance();
    for (size_t i = 1; i < req.size(); i += 2) {
        store.set(req[i], req[i + 1]);
    }
    
    return std::make_unique<SimpleString>("OK");
}

// ==================== List Commands ====================

cmd_ret_type cmd_lpush(const std::vector<std::string>& req) {
    if (req.size() < 3) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'lpush' command");
    }
    
    std::vector<std::string> values(req.begin() + 2, req.end());
    size_t len = Store::getInstance().lpush(req[1], values);
    return std::make_unique<Integer>(static_cast<int64_t>(len));
}

cmd_ret_type cmd_rpush(const std::vector<std::string>& req) {
    if (req.size() < 3) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'rpush' command");
    }
    
    std::vector<std::string> values(req.begin() + 2, req.end());
    size_t len = Store::getInstance().rpush(req[1], values);
    return std::make_unique<Integer>(static_cast<int64_t>(len));
}

cmd_ret_type cmd_lpop(const std::vector<std::string>& req) {
    if (req.size() != 2) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'lpop' command");
    }
    
    std::string value = Store::getInstance().lpop(req[1]);
    if (value.empty()) {
        return std::make_unique<NullString>();
    }
    return std::make_unique<BulkString>(value);
}

cmd_ret_type cmd_rpop(const std::vector<std::string>& req) {
    if (req.size() != 2) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'rpop' command");
    }
    
    std::string value = Store::getInstance().rpop(req[1]);
    if (value.empty()) {
        return std::make_unique<NullString>();
    }
    return std::make_unique<BulkString>(value);
}

cmd_ret_type cmd_lrange(const std::vector<std::string>& req) {
    if (req.size() != 4) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'lrange' command");
    }
    
    try {
        int64_t start = std::stoll(req[2]);
        int64_t stop = std::stoll(req[3]);
        
        auto values = Store::getInstance().lrange(req[1], start, stop);
        auto arr = std::make_unique<Array>();
        for (const auto& val : values) {
            arr->add_element(std::make_unique<BulkString>(val));
        }
        return arr;
    } catch (...) {
        return std::make_unique<Error>("ERR value is not an integer or out of range");
    }
}

cmd_ret_type cmd_llen(const std::vector<std::string>& req) {
    if (req.size() != 2) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'llen' command");
    }
    
    size_t len = Store::getInstance().llen(req[1]);
    return std::make_unique<Integer>(static_cast<int64_t>(len));
}

cmd_ret_type cmd_lset(const std::vector<std::string>& req) {
    if (req.size() != 4) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'lset' command");
    }
    
    try {
        int64_t index = std::stoll(req[2]);
        if (Store::getInstance().lset(req[1], index, req[3])) {
            return std::make_unique<SimpleString>("OK");
        }
        return std::make_unique<Error>("ERR index out of range");
    } catch (...) {
        return std::make_unique<Error>("ERR value is not an integer or out of range");
    }
}

cmd_ret_type cmd_lindex(const std::vector<std::string>& req) {
    if (req.size() != 3) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'lindex' command");
    }
    
    try {
        int64_t index = std::stoll(req[2]);
        std::string value = Store::getInstance().lindex(req[1], index);
        if (value.empty()) {
            return std::make_unique<NullString>();
        }
        return std::make_unique<BulkString>(value);
    } catch (...) {
        return std::make_unique<Error>("ERR value is not an integer or out of range");
    }
}

cmd_ret_type cmd_lrem(const std::vector<std::string>& req) {
    if (req.size() != 4) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'lrem' command");
    }
    
    try {
        int64_t count = std::stoll(req[2]);
        size_t removed = Store::getInstance().lrem(req[1], count, req[3]);
        return std::make_unique<Integer>(static_cast<int64_t>(removed));
    } catch (...) {
        return std::make_unique<Error>("ERR value is not an integer or out of range");
    }
}

// ==================== Hash Commands ====================

cmd_ret_type cmd_hset(const std::vector<std::string>& req) {
    if (req.size() < 4 || (req.size() - 2) % 2 != 0) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'hset' command");
    }
    
    auto& store = Store::getInstance();
    int64_t newFields = 0;
    
    for (size_t i = 2; i < req.size(); i += 2) {
        if (store.hset(req[1], req[i], req[i + 1])) {
            ++newFields;
        }
    }
    
    return std::make_unique<Integer>(newFields);
}

cmd_ret_type cmd_hget(const std::vector<std::string>& req) {
    if (req.size() != 3) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'hget' command");
    }
    
    std::string value;
    if (Store::getInstance().hget(req[1], req[2], value)) {
        return std::make_unique<BulkString>(value);
    }
    return std::make_unique<NullString>();
}

cmd_ret_type cmd_hdel(const std::vector<std::string>& req) {
    if (req.size() < 3) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'hdel' command");
    }
    
    auto& store = Store::getInstance();
    int64_t deleted = 0;
    
    for (size_t i = 2; i < req.size(); ++i) {
        if (store.hdel(req[1], req[i])) {
            ++deleted;
        }
    }
    
    return std::make_unique<Integer>(deleted);
}

cmd_ret_type cmd_hexists(const std::vector<std::string>& req) {
    if (req.size() != 3) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'hexists' command");
    }
    
    bool exists = Store::getInstance().hexists(req[1], req[2]);
    return std::make_unique<Integer>(exists ? 1 : 0);
}

cmd_ret_type cmd_hgetall(const std::vector<std::string>& req) {
    if (req.size() != 2) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'hgetall' command");
    }
    
    auto fields = Store::getInstance().hgetall(req[1]);
    auto arr = std::make_unique<Array>();
    
    for (const auto& [field, value] : fields) {
        arr->add_element(std::make_unique<BulkString>(field));
        arr->add_element(std::make_unique<BulkString>(value));
    }
    
    return arr;
}

cmd_ret_type cmd_hkeys(const std::vector<std::string>& req) {
    if (req.size() != 2) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'hkeys' command");
    }
    
    auto keys = Store::getInstance().hkeys(req[1]);
    auto arr = std::make_unique<Array>();
    
    for (const auto& key : keys) {
        arr->add_element(std::make_unique<BulkString>(key));
    }
    
    return arr;
}

cmd_ret_type cmd_hvals(const std::vector<std::string>& req) {
    if (req.size() != 2) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'hvals' command");
    }
    
    auto vals = Store::getInstance().hvals(req[1]);
    auto arr = std::make_unique<Array>();
    
    for (const auto& val : vals) {
        arr->add_element(std::make_unique<BulkString>(val));
    }
    
    return arr;
}

cmd_ret_type cmd_hlen(const std::vector<std::string>& req) {
    if (req.size() != 2) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'hlen' command");
    }
    
    size_t len = Store::getInstance().hlen(req[1]);
    return std::make_unique<Integer>(static_cast<int64_t>(len));
}

cmd_ret_type cmd_hincrby(const std::vector<std::string>& req) {
    if (req.size() != 4) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'hincrby' command");
    }
    
    try {
        int64_t delta = std::stoll(req[3]);
        int64_t result = Store::getInstance().hincrby(req[1], req[2], delta);
        return std::make_unique<Integer>(result);
    } catch (const std::exception& e) {
        return std::make_unique<Error>(e.what());
    }
}

cmd_ret_type cmd_hmset(const std::vector<std::string>& req) {
    if (req.size() < 4 || (req.size() - 2) % 2 != 0) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'hmset' command");
    }
    
    std::vector<std::pair<std::string, std::string>> fields;
    for (size_t i = 2; i < req.size(); i += 2) {
        fields.emplace_back(req[i], req[i + 1]);
    }
    
    Store::getInstance().hmset(req[1], fields);
    return std::make_unique<SimpleString>("OK");
}

cmd_ret_type cmd_hmget(const std::vector<std::string>& req) {
    if (req.size() < 3) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'hmget' command");
    }
    
    auto& store = Store::getInstance();
    auto arr = std::make_unique<Array>();
    
    for (size_t i = 2; i < req.size(); ++i) {
        std::string value;
        if (store.hget(req[1], req[i], value)) {
            arr->add_element(std::make_unique<BulkString>(value));
        } else {
            arr->add_element(std::make_unique<NullString>());
        }
    }
    
    return arr;
}

// ==================== Set Commands ====================

cmd_ret_type cmd_sadd(const std::vector<std::string>& req) {
    if (req.size() < 3) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'sadd' command");
    }
    
    std::vector<std::string> members(req.begin() + 2, req.end());
    size_t added = Store::getInstance().sadd(req[1], members);
    return std::make_unique<Integer>(static_cast<int64_t>(added));
}

cmd_ret_type cmd_srem(const std::vector<std::string>& req) {
    if (req.size() < 3) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'srem' command");
    }
    
    std::vector<std::string> members(req.begin() + 2, req.end());
    size_t removed = Store::getInstance().srem(req[1], members);
    return std::make_unique<Integer>(static_cast<int64_t>(removed));
}

cmd_ret_type cmd_sismember(const std::vector<std::string>& req) {
    if (req.size() != 3) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'sismember' command");
    }
    
    bool isMember = Store::getInstance().sismember(req[1], req[2]);
    return std::make_unique<Integer>(isMember ? 1 : 0);
}

cmd_ret_type cmd_smembers(const std::vector<std::string>& req) {
    if (req.size() != 2) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'smembers' command");
    }
    
    auto members = Store::getInstance().smembers(req[1]);
    auto arr = std::make_unique<Array>();
    
    for (const auto& member : members) {
        arr->add_element(std::make_unique<BulkString>(member));
    }
    
    return arr;
}

cmd_ret_type cmd_scard(const std::vector<std::string>& req) {
    if (req.size() != 2) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'scard' command");
    }
    
    size_t card = Store::getInstance().scard(req[1]);
    return std::make_unique<Integer>(static_cast<int64_t>(card));
}

cmd_ret_type cmd_spop(const std::vector<std::string>& req) {
    if (req.size() != 2) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'spop' command");
    }
    
    std::string member = Store::getInstance().spop(req[1]);
    if (member.empty()) {
        return std::make_unique<NullString>();
    }
    return std::make_unique<BulkString>(member);
}

cmd_ret_type cmd_sinter(const std::vector<std::string>& req) {
    if (req.size() < 2) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'sinter' command");
    }
    
    std::vector<std::string> keys(req.begin() + 1, req.end());
    auto members = Store::getInstance().sinter(keys);
    auto arr = std::make_unique<Array>();
    
    for (const auto& member : members) {
        arr->add_element(std::make_unique<BulkString>(member));
    }
    
    return arr;
}

cmd_ret_type cmd_sunion(const std::vector<std::string>& req) {
    if (req.size() < 2) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'sunion' command");
    }
    
    std::vector<std::string> keys(req.begin() + 1, req.end());
    auto members = Store::getInstance().sunion(keys);
    auto arr = std::make_unique<Array>();
    
    for (const auto& member : members) {
        arr->add_element(std::make_unique<BulkString>(member));
    }
    
    return arr;
}

cmd_ret_type cmd_sdiff(const std::vector<std::string>& req) {
    if (req.size() < 2) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'sdiff' command");
    }
    
    std::vector<std::string> keys(req.begin() + 1, req.end());
    auto members = Store::getInstance().sdiff(keys);
    auto arr = std::make_unique<Array>();
    
    for (const auto& member : members) {
        arr->add_element(std::make_unique<BulkString>(member));
    }
    
    return arr;
}

// ==================== Key Commands ====================

cmd_ret_type cmd_del(const std::vector<std::string>& req) {
    if (req.size() < 2) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'del' command");
    }
    
    std::vector<std::string> keys(req.begin() + 1, req.end());
    size_t deleted = Store::getInstance().del(keys);
    return std::make_unique<Integer>(static_cast<int64_t>(deleted));
}

cmd_ret_type cmd_exists(const std::vector<std::string>& req) {
    if (req.size() < 2) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'exists' command");
    }
    
    auto& store = Store::getInstance();
    int64_t count = 0;
    
    for (size_t i = 1; i < req.size(); ++i) {
        if (store.exists(req[i])) {
            ++count;
        }
    }
    
    return std::make_unique<Integer>(count);
}

cmd_ret_type cmd_expire(const std::vector<std::string>& req) {
    if (req.size() != 3) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'expire' command");
    }
    
    try {
        int64_t seconds = std::stoll(req[2]);
        bool set = Store::getInstance().expire(req[1], std::chrono::seconds(seconds));
        return std::make_unique<Integer>(set ? 1 : 0);
    } catch (...) {
        return std::make_unique<Error>("ERR value is not an integer or out of range");
    }
}

cmd_ret_type cmd_expireat(const std::vector<std::string>& req) {
    if (req.size() != 3) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'expireat' command");
    }
    
    try {
        int64_t timestamp = std::stoll(req[2]);
        auto expiry = std::chrono::system_clock::time_point(
            std::chrono::seconds(timestamp));
        bool set = Store::getInstance().expireAt(req[1], expiry);
        return std::make_unique<Integer>(set ? 1 : 0);
    } catch (...) {
        return std::make_unique<Error>("ERR value is not an integer or out of range");
    }
}

cmd_ret_type cmd_pexpire(const std::vector<std::string>& req) {
    if (req.size() != 3) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'pexpire' command");
    }
    
    try {
        int64_t ms = std::stoll(req[2]);
        bool set = Store::getInstance().pexpire(req[1], std::chrono::milliseconds(ms));
        return std::make_unique<Integer>(set ? 1 : 0);
    } catch (...) {
        return std::make_unique<Error>("ERR value is not an integer or out of range");
    }
}

cmd_ret_type cmd_pexpireat(const std::vector<std::string>& req) {
    if (req.size() != 3) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'pexpireat' command");
    }
    
    try {
        int64_t timestamp = std::stoll(req[2]);
        auto expiry = std::chrono::system_clock::time_point(
            std::chrono::milliseconds(timestamp));
        bool set = Store::getInstance().expireAt(req[1], expiry);
        return std::make_unique<Integer>(set ? 1 : 0);
    } catch (...) {
        return std::make_unique<Error>("ERR value is not an integer or out of range");
    }
}

cmd_ret_type cmd_ttl(const std::vector<std::string>& req) {
    if (req.size() != 2) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'ttl' command");
    }
    
    int64_t ttl = Store::getInstance().ttl(req[1]);
    return std::make_unique<Integer>(ttl);
}

cmd_ret_type cmd_pttl(const std::vector<std::string>& req) {
    if (req.size() != 2) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'pttl' command");
    }
    
    int64_t pttl = Store::getInstance().pttl(req[1]);
    return std::make_unique<Integer>(pttl);
}

cmd_ret_type cmd_persist(const std::vector<std::string>& req) {
    if (req.size() != 2) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'persist' command");
    }
    
    bool removed = Store::getInstance().persist(req[1]);
    return std::make_unique<Integer>(removed ? 1 : 0);
}

cmd_ret_type cmd_type(const std::vector<std::string>& req) {
    if (req.size() != 2) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'type' command");
    }
    
    std::string type = Store::getInstance().type(req[1]);
    return std::make_unique<SimpleString>(type);
}

cmd_ret_type cmd_rename(const std::vector<std::string>& req) {
    if (req.size() != 3) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'rename' command");
    }
    
    if (Store::getInstance().rename(req[1], req[2])) {
        return std::make_unique<SimpleString>("OK");
    }
    return std::make_unique<Error>("ERR no such key");
}

cmd_ret_type cmd_renamenx(const std::vector<std::string>& req) {
    if (req.size() != 3) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'renamenx' command");
    }
    
    if (!Store::getInstance().exists(req[1])) {
        return std::make_unique<Error>("ERR no such key");
    }
    
    bool renamed = Store::getInstance().renameNx(req[1], req[2]);
    return std::make_unique<Integer>(renamed ? 1 : 0);
}

cmd_ret_type cmd_keys(const std::vector<std::string>& req) {
    if (req.size() != 2) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'keys' command");
    }
    
    auto keys = Store::getInstance().keys(req[1]);
    auto arr = std::make_unique<Array>();
    
    for (const auto& key : keys) {
        arr->add_element(std::make_unique<BulkString>(key));
    }
    
    return arr;
}

// ==================== Server Commands ====================

cmd_ret_type cmd_ping(const std::vector<std::string>& req) {
    if (req.size() > 2) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'ping' command");
    }
    
    if (req.size() == 1) {
        return std::make_unique<SimpleString>("PONG");
    }
    return std::make_unique<BulkString>(req[1]);
}

cmd_ret_type cmd_echo(const std::vector<std::string>& req) {
    if (req.size() != 2) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'echo' command");
    }
    return std::make_unique<BulkString>(req[1]);
}

cmd_ret_type cmd_save(const std::vector<std::string>& req) {
    (void)req;
    if (Store::getInstance().dump()) {
        return std::make_unique<SimpleString>("OK");
    }
    return std::make_unique<Error>("ERR failed to save database");
}

cmd_ret_type cmd_bgsave(const std::vector<std::string>& req) {
    (void)req;
    getBackgroundThreadPool().execute([]() {
        Store::getInstance().dump();
    });
    return std::make_unique<SimpleString>("Background saving started");
}

cmd_ret_type cmd_dbsize(const std::vector<std::string>& req) {
    (void)req;
    size_t size = Store::getInstance().dbsize();
    return std::make_unique<Integer>(static_cast<int64_t>(size));
}

cmd_ret_type cmd_flushdb(const std::vector<std::string>& req) {
    (void)req;
    Store::getInstance().clear();
    return std::make_unique<SimpleString>("OK");
}

cmd_ret_type cmd_flushall(const std::vector<std::string>& req) {
    return cmd_flushdb(req);
}

cmd_ret_type cmd_info(const std::vector<std::string>& req) {
    (void)req;
    
    auto stats = Store::getInstance().getStats();
    auto uptime = std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now() - stats.startTime).count();
    
    std::ostringstream oss;
    oss << "# Server\r\n";
    oss << "raidriar_version:1.0.0\r\n";
    oss << "tcp_port:" << GlobalConfig.port << "\r\n";
    oss << "uptime_in_seconds:" << uptime << "\r\n";
    oss << "\r\n# Keyspace\r\n";
    oss << "string_keys:" << stats.stringKeys << "\r\n";
    oss << "list_keys:" << stats.listKeys << "\r\n";
    oss << "hash_keys:" << stats.hashKeys << "\r\n";
    oss << "set_keys:" << stats.setKeys << "\r\n";
    oss << "total_items:" << stats.totalItems << "\r\n";
    oss << "evicted_keys:" << stats.evictedKeys << "\r\n";
    oss << "\r\n# ThreadPool\r\n";
    oss << "client_pool_active:" << getClientThreadPool().getActiveThreads() << "\r\n";
    oss << "client_pool_total:" << getClientThreadPool().getTotalThreads() << "\r\n";
    oss << "client_pool_queue:" << getClientThreadPool().getQueueSize() << "\r\n";
    oss << "tasks_completed:" << getClientThreadPool().getTasksCompleted() << "\r\n";
    
    return std::make_unique<BulkString>(oss.str());
}

cmd_ret_type cmd_config(const std::vector<std::string>& req) {
    if (req.size() < 2) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'config' command");
    }
    
    std::string subCmd = to_lower(req[1]);
    
    if (subCmd == "get" && req.size() >= 3) {
        auto arr = std::make_unique<Array>();
        arr->add_element(std::make_unique<BulkString>("save"));
        arr->add_element(std::make_unique<BulkString>("900 1"));
        return arr;
    }
    
    return std::make_unique<SimpleString>("OK");
}

cmd_ret_type cmd_time(const std::vector<std::string>& req) {
    (void)req;
    
    auto now = std::chrono::system_clock::now();
    auto seconds = std::chrono::duration_cast<std::chrono::seconds>(
        now.time_since_epoch()).count();
    auto microseconds = std::chrono::duration_cast<std::chrono::microseconds>(
        now.time_since_epoch()).count() % 1000000;
    
    auto arr = std::make_unique<Array>();
    arr->add_element(std::make_unique<BulkString>(std::to_string(seconds)));
    arr->add_element(std::make_unique<BulkString>(std::to_string(microseconds)));
    return arr;
}

cmd_ret_type cmd_debug(const std::vector<std::string>& req) {
    if (req.size() < 2) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'debug' command");
    }
    
    std::string subCmd = to_lower(req[1]);
    
    if (subCmd == "sleep" && req.size() >= 3) {
        try {
            double seconds = std::stod(req[2]);
            std::this_thread::sleep_for(
                std::chrono::milliseconds(static_cast<int>(seconds * 1000)));
            return std::make_unique<SimpleString>("OK");
        } catch (...) {
            return std::make_unique<Error>("ERR invalid sleep time");
        }
    }
    
    return std::make_unique<SimpleString>("OK");
}

cmd_ret_type cmd_client(const std::vector<std::string>& req) {
    if (req.size() < 2) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'client' command");
    }
    
    std::string subCmd = to_lower(req[1]);
    
    if (subCmd == "list") {
        return std::make_unique<BulkString>("id=1 addr=127.0.0.1 fd=0 name=\r\n");
    } else if (subCmd == "setname" && req.size() >= 3) {
        return std::make_unique<SimpleString>("OK");
    } else if (subCmd == "getname") {
        return std::make_unique<NullString>();
    }
    
    return std::make_unique<SimpleString>("OK");
}

} // namespace raidriar
