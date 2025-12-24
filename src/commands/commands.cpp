#include "commands.h"
#include "../core/store.h"
#include "../utils/config.h"
#include <climits>

namespace raidriar {

std::unordered_map<std::string, redis_func_type> cmd_map = {
    {"ping",    redis_ping},
    {"echo",    redis_echo},
    {"set",     redis_set},
    {"get",     redis_get},
    {"exists",  redis_exists},
    {"del",     redis_del},
    {"incr",    redis_incr},
    {"decr",    redis_decr},
    {"lpush",   redis_lpush},
    {"rpush",   redis_rpush},
    {"lrange",  redis_lrange},
    {"save",    redis_save},
    {"config",  redis_config},
    {"keys",    redis_keys},
    {"dbsize",  redis_dbsize},
    {"flushdb", redis_flushdb},
    {"info",    redis_info},
};

redis_func_type get_redis_func(const std::string& cmd_name) {
    auto it = cmd_map.find(cmd_name);
    if (it != cmd_map.end()) {
        return it->second;
    }
    throw RedisServerError(cmd_name + " not found!");
}

bool command_exists(const std::string& cmd_name) {
    return cmd_map.find(cmd_name) != cmd_map.end();
}

std::vector<std::string> get_all_commands() {
    std::vector<std::string> commands;
    for (const auto& [name, _] : cmd_map) {
        commands.push_back(name);
    }
    return commands;
}

cmd_ret_type redis_ping(const std::vector<std::string>& req) {
    if (req.size() == 0 || req[0] != "ping") {
        throw RedisServerError("Bad input");
    }

    if (req.size() > 2) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'ping' command");
    }
    if (req.size() == 1) {
        return std::make_unique<SimpleString>("PONG");
    }
    return std::make_unique<BulkString>(req[1]);
}

cmd_ret_type redis_echo(const std::vector<std::string>& req) {
    if (req.size() == 0 || req[0] != "echo") {
        throw RedisServerError("Bad input");
    }

    if (req.size() != 2) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'echo' command");
    }
    return std::make_unique<SimpleString>(req[1]);
}

cmd_ret_type redis_set(const std::vector<std::string>& req) {
    if (req.size() == 0 || req[0] != "set") {
        throw RedisServerError("Bad input");
    }

    std::time_t expiry_epoch = LONG_MAX;
    size_t i = 3;
    
    if (req.size() < 3) {
        return std::make_unique<Error>("ERR syntax error");
    }

    while (i < req.size()) {
        std::string opt = to_lower(req[i]);
        
        if (opt == "ex") {
            i++;
            if (i >= req.size()) {
                return std::make_unique<Error>("ERR syntax error");
            }
            try {
                std::time_t expiry_from_now = std::stol(req[i]);
                auto now = std::chrono::system_clock::now();
                auto expiry = now + std::chrono::seconds(expiry_from_now);
                expiry_epoch = std::chrono::system_clock::to_time_t(expiry);
            } catch (const std::exception&) {
                return std::make_unique<Error>("ERR value is not an integer or out of range");
            }
        } else if (opt == "px") {
            i++;
            if (i >= req.size()) {
                return std::make_unique<Error>("ERR syntax error");
            }
            try {
                std::time_t expiry_from_now = std::stol(req[i]) / 1000;
                auto now = std::chrono::system_clock::now();
                auto expiry = now + std::chrono::seconds(expiry_from_now);
                expiry_epoch = std::chrono::system_clock::to_time_t(expiry);
            } catch (const std::exception&) {
                return std::make_unique<Error>("ERR value is not an integer or out of range");
            }
        } else if (opt == "exat") {
            i++;
            if (i >= req.size()) {
                return std::make_unique<Error>("ERR syntax error");
            }
            try {
                expiry_epoch = std::stol(req[i]);
            } catch (const std::exception&) {
                return std::make_unique<Error>("ERR value is not an integer or out of range");
            }
        } else if (opt == "pxat") {
            i++;
            if (i >= req.size()) {
                return std::make_unique<Error>("ERR syntax error");
            }
            try {
                expiry_epoch = std::stol(req[i]) / 1000;
            } catch (const std::exception&) {
                return std::make_unique<Error>("ERR value is not an integer or out of range");
            }
        } else {
            return std::make_unique<Error>("ERR syntax error");
        }
        ++i;
    }

    RedisStore::getInstance().set(req[1], req[2], expiry_epoch);
    return std::make_unique<SimpleString>("OK");
}

cmd_ret_type redis_get(const std::vector<std::string>& req) {
    if (req.size() == 0 || req[0] != "get") {
        throw RedisServerError("Bad input");
    }

    if (req.size() != 2) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'get' command");
    }
    
    std::string output;
    bool found = RedisStore::getInstance().get(req[1], output);

    if (!found) {
        return std::make_unique<NullString>();
    }
    return std::make_unique<SimpleString>(output);
}

cmd_ret_type redis_exists(const std::vector<std::string>& req) {
    if (req.size() == 0 || req[0] != "exists") {
        throw RedisServerError("Bad input");
    }

    if (req.size() < 2) {
        return std::make_unique<Error>("ERR syntax error");
    }

    int count = 0;
    for (size_t i = 1; i < req.size(); i++) {
        if (RedisStore::getInstance().exists(req[i])) {
            count++;
        }
    }
    return std::make_unique<Integer>(count);
}

cmd_ret_type redis_del(const std::vector<std::string>& req) {
    if (req.size() == 0 || req[0] != "del") {
        throw RedisServerError("Bad input");
    }

    if (req.size() < 2) {
        return std::make_unique<Error>("ERR syntax error");
    }

    int count = 0;
    for (size_t i = 1; i < req.size(); i++) {
        count += RedisStore::getInstance().erase(req[i]);
    }
    return std::make_unique<Integer>(count);
}

cmd_ret_type redis_incr(const std::vector<std::string>& req) {
    if (req.size() == 0 || req[0] != "incr") {
        throw RedisServerError("Bad input");
    }

    if (req.size() != 2) {
        return std::make_unique<Error>("ERR syntax error");
    }

    try {
        int64_t res = RedisStore::getInstance().incr(req[1]);
        return std::make_unique<Integer>(res);
    } catch (const std::exception&) {
        return std::make_unique<Error>("ERR value is not an integer or out of range");
    }
}

cmd_ret_type redis_decr(const std::vector<std::string>& req) {
    if (req.size() == 0 || req[0] != "decr") {
        throw RedisServerError("Bad input");
    }

    if (req.size() != 2) {
        return std::make_unique<Error>("ERR syntax error");
    }

    try {
        int64_t res = RedisStore::getInstance().incr(req[1], true);
        return std::make_unique<Integer>(res);
    } catch (const std::exception&) {
        return std::make_unique<Error>("ERR value is not an integer or out of range");
    }
}

cmd_ret_type redis_lpush(const std::vector<std::string>& req) {
    if (req.size() == 0 || req[0] != "lpush") {
        throw RedisServerError("Bad input");
    }

    if (req.size() < 3) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'lpush' command");
    }

    std::vector<std::string> vals(req.begin() + 2, req.end());
    int res = RedisStore::getInstance().lpush(req[1], vals);
    return std::make_unique<Integer>(res);
}

cmd_ret_type redis_rpush(const std::vector<std::string>& req) {
    if (req.size() == 0 || req[0] != "rpush") {
        throw RedisServerError("Bad input");
    }

    if (req.size() < 3) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'rpush' command");
    }

    std::vector<std::string> vals(req.begin() + 2, req.end());
    int res = RedisStore::getInstance().lpush(req[1], vals, true);
    return std::make_unique<Integer>(res);
}

cmd_ret_type redis_lrange(const std::vector<std::string>& req) {
    if (req.size() == 0 || req[0] != "lrange") {
        throw RedisServerError("Bad input");
    }

    if (req.size() != 4) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'lrange' command");
    }

    try {
        int64_t start = std::stoll(req[2]);
        int64_t end = std::stoll(req[3]);
        
        auto res = RedisStore::getInstance().lrange(req[1], start, end);
        auto arr = std::make_unique<Array>();
        
        for (const auto& str : res) {
            arr->add_element(std::make_unique<BulkString>(str));
        }
        
        return arr;
    } catch (const std::exception&) {
        return std::make_unique<Error>("ERR value is not an integer or out of range");
    }
}

cmd_ret_type redis_save(const std::vector<std::string>& req) {
    if (req.size() == 0 || req[0] != "save") {
        throw RedisServerError("Bad input");
    }

    if (req.size() > 1) {
        return std::make_unique<Error>("ERR wrong number of arguments for 'save' command");
    }

    if (RedisStore::getInstance().dump()) {
        return std::make_unique<SimpleString>("OK");
    }
    return std::make_unique<Error>("Could not save! Make sure statefile path exists!");
}

cmd_ret_type redis_config_get(const std::vector<std::string>& /*req*/) {
    // Hardcoded for redis-benchmark compatibility
    auto arr = std::make_unique<Array>();
    arr->add_element(std::make_unique<BulkString>("900"));
    arr->add_element(std::make_unique<BulkString>("1"));
    return arr;
}

cmd_ret_type redis_config(const std::vector<std::string>& req) {
    if (req.size() == 0 || req[0] != "config") {
        throw RedisServerError("Bad input");
    }
    return redis_config_get(req);
}

cmd_ret_type redis_keys(const std::vector<std::string>& req) {
    if (req.size() == 0 || req[0] != "keys") {
        throw RedisServerError("Bad input");
    }

    // Simple implementation - returns all keys (pattern matching not implemented)
    auto keys = RedisStore::getInstance().getAllKeys();
    auto arr = std::make_unique<Array>();
    
    for (const auto& [key, _] : keys) {
        arr->add_element(std::make_unique<BulkString>(key));
    }
    
    return arr;
}

cmd_ret_type redis_dbsize(const std::vector<std::string>& req) {
    if (req.size() == 0 || req[0] != "dbsize") {
        throw RedisServerError("Bad input");
    }

    auto stats = RedisStore::getInstance().getStats();
    return std::make_unique<Integer>(stats.string_keys + stats.list_keys);
}

cmd_ret_type redis_flushdb(const std::vector<std::string>& req) {
    if (req.size() == 0 || req[0] != "flushdb") {
        throw RedisServerError("Bad input");
    }

    RedisStore::getInstance().clear();
    return std::make_unique<SimpleString>("OK");
}

cmd_ret_type redis_info(const std::vector<std::string>& req) {
    if (req.size() == 0 || req[0] != "info") {
        throw RedisServerError("Bad input");
    }

    auto stats = RedisStore::getInstance().getStats();
    
    std::string info = "# Server\r\n";
    info += "raidriar_version:1.0.0\r\n";
    info += "tcp_port:" + std::to_string(GlobalConfig.port) + "\r\n";
    info += "\r\n# Keyspace\r\n";
    info += "string_keys:" + std::to_string(stats.string_keys) + "\r\n";
    info += "list_keys:" + std::to_string(stats.list_keys) + "\r\n";
    info += "total_items:" + std::to_string(stats.total_items) + "\r\n";
    
    return std::make_unique<BulkString>(info);
}

} // namespace raidriar

