#pragma once

#include <unordered_map>
#include <functional>
#include <memory>
#include "../core/types.h"
#include "../utils/common.h"

namespace raidriar {

using cmd_ret_type = std::unique_ptr<RObject>;
using redis_func_type = std::function<cmd_ret_type(const std::vector<std::string>&)>;

// Command function declarations
#define REDIS_CMD(NAME) cmd_ret_type redis_##NAME(const std::vector<std::string>& req);

REDIS_CMD(ping)
REDIS_CMD(echo)
REDIS_CMD(set)
REDIS_CMD(get)
REDIS_CMD(exists)
REDIS_CMD(del)
REDIS_CMD(incr)
REDIS_CMD(decr)
REDIS_CMD(lpush)
REDIS_CMD(rpush)
REDIS_CMD(lrange)
REDIS_CMD(save)
REDIS_CMD(config)
REDIS_CMD(keys)
REDIS_CMD(dbsize)
REDIS_CMD(flushdb)
REDIS_CMD(info)

/**
 * Get the function handler for a given command name
 */
redis_func_type get_redis_func(const std::string& cmd_name);

/**
 * Check if a command exists
 */
bool command_exists(const std::string& cmd_name);

/**
 * Get list of all supported commands
 */
std::vector<std::string> get_all_commands();

} // namespace raidriar

