#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <unordered_map>
#include "../core/types.h"
#include "../utils/common.h"

namespace raidriar {

using cmd_ret_type = std::unique_ptr<RObject>;
using redis_func_type = std::function<cmd_ret_type(const std::vector<std::string>&)>;

// Command dispatcher
redis_func_type get_redis_func(const std::string& cmd_name);
bool command_exists(const std::string& cmd_name);
std::vector<std::string> get_all_commands();

// ==================== String Commands ====================
cmd_ret_type cmd_set(const std::vector<std::string>& req);
cmd_ret_type cmd_get(const std::vector<std::string>& req);
cmd_ret_type cmd_incr(const std::vector<std::string>& req);
cmd_ret_type cmd_decr(const std::vector<std::string>& req);
cmd_ret_type cmd_incrby(const std::vector<std::string>& req);
cmd_ret_type cmd_decrby(const std::vector<std::string>& req);
cmd_ret_type cmd_setnx(const std::vector<std::string>& req);
cmd_ret_type cmd_setex(const std::vector<std::string>& req);
cmd_ret_type cmd_psetex(const std::vector<std::string>& req);
cmd_ret_type cmd_getset(const std::vector<std::string>& req);
cmd_ret_type cmd_append(const std::vector<std::string>& req);
cmd_ret_type cmd_strlen(const std::vector<std::string>& req);
cmd_ret_type cmd_mget(const std::vector<std::string>& req);
cmd_ret_type cmd_mset(const std::vector<std::string>& req);

// ==================== List Commands ====================
cmd_ret_type cmd_lpush(const std::vector<std::string>& req);
cmd_ret_type cmd_rpush(const std::vector<std::string>& req);
cmd_ret_type cmd_lpop(const std::vector<std::string>& req);
cmd_ret_type cmd_rpop(const std::vector<std::string>& req);
cmd_ret_type cmd_lrange(const std::vector<std::string>& req);
cmd_ret_type cmd_llen(const std::vector<std::string>& req);
cmd_ret_type cmd_lset(const std::vector<std::string>& req);
cmd_ret_type cmd_lindex(const std::vector<std::string>& req);
cmd_ret_type cmd_lrem(const std::vector<std::string>& req);

// ==================== Hash Commands ====================
cmd_ret_type cmd_hset(const std::vector<std::string>& req);
cmd_ret_type cmd_hget(const std::vector<std::string>& req);
cmd_ret_type cmd_hdel(const std::vector<std::string>& req);
cmd_ret_type cmd_hexists(const std::vector<std::string>& req);
cmd_ret_type cmd_hgetall(const std::vector<std::string>& req);
cmd_ret_type cmd_hkeys(const std::vector<std::string>& req);
cmd_ret_type cmd_hvals(const std::vector<std::string>& req);
cmd_ret_type cmd_hlen(const std::vector<std::string>& req);
cmd_ret_type cmd_hincrby(const std::vector<std::string>& req);
cmd_ret_type cmd_hmset(const std::vector<std::string>& req);
cmd_ret_type cmd_hmget(const std::vector<std::string>& req);

// ==================== Set Commands ====================
cmd_ret_type cmd_sadd(const std::vector<std::string>& req);
cmd_ret_type cmd_srem(const std::vector<std::string>& req);
cmd_ret_type cmd_sismember(const std::vector<std::string>& req);
cmd_ret_type cmd_smembers(const std::vector<std::string>& req);
cmd_ret_type cmd_scard(const std::vector<std::string>& req);
cmd_ret_type cmd_spop(const std::vector<std::string>& req);
cmd_ret_type cmd_sinter(const std::vector<std::string>& req);
cmd_ret_type cmd_sunion(const std::vector<std::string>& req);
cmd_ret_type cmd_sdiff(const std::vector<std::string>& req);

// ==================== Key Commands ====================
cmd_ret_type cmd_del(const std::vector<std::string>& req);
cmd_ret_type cmd_exists(const std::vector<std::string>& req);
cmd_ret_type cmd_expire(const std::vector<std::string>& req);
cmd_ret_type cmd_expireat(const std::vector<std::string>& req);
cmd_ret_type cmd_pexpire(const std::vector<std::string>& req);
cmd_ret_type cmd_pexpireat(const std::vector<std::string>& req);
cmd_ret_type cmd_ttl(const std::vector<std::string>& req);
cmd_ret_type cmd_pttl(const std::vector<std::string>& req);
cmd_ret_type cmd_persist(const std::vector<std::string>& req);
cmd_ret_type cmd_type(const std::vector<std::string>& req);
cmd_ret_type cmd_rename(const std::vector<std::string>& req);
cmd_ret_type cmd_renamenx(const std::vector<std::string>& req);
cmd_ret_type cmd_keys(const std::vector<std::string>& req);

// ==================== Server Commands ====================
cmd_ret_type cmd_ping(const std::vector<std::string>& req);
cmd_ret_type cmd_echo(const std::vector<std::string>& req);
cmd_ret_type cmd_save(const std::vector<std::string>& req);
cmd_ret_type cmd_bgsave(const std::vector<std::string>& req);
cmd_ret_type cmd_dbsize(const std::vector<std::string>& req);
cmd_ret_type cmd_flushdb(const std::vector<std::string>& req);
cmd_ret_type cmd_flushall(const std::vector<std::string>& req);
cmd_ret_type cmd_info(const std::vector<std::string>& req);
cmd_ret_type cmd_config(const std::vector<std::string>& req);
cmd_ret_type cmd_time(const std::vector<std::string>& req);
cmd_ret_type cmd_debug(const std::vector<std::string>& req);
cmd_ret_type cmd_client(const std::vector<std::string>& req);

} // namespace raidriar
