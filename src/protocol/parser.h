#pragma once

#include <string>
#include <vector>
#include "../utils/common.h"

#define NULL_BULK_STRING "NULL"
#define READ_CACHE_MAX 8192
#define ITEM_LEN_MAX 536870912 // 512 MB

namespace raidriar {

/**
 * RESPParser implements the deserialization logic for Redis Serialization Protocol (RESP).
 * Each client request is an array of bulk strings.
 * 
 * The parser maintains a read cache to minimize expensive read syscalls.
 */
class RESPParser {
public:
    explicit RESPParser(int fd) : _read_fd(fd), _read_cache("") {}

    /**
     * Read a new request from _read_fd.
     * Returns the request as a vector of strings with first element being command name.
     */
    std::vector<std::string> read_new_request();

protected:
    bool _validate_array_size(const std::string& size_item);
    bool _validate_bstr_size(const std::string& size_item);
    bool _validate_crlf(const std::string& bstr);
    bool _cache_has_valid_item(std::string& item);
    void _update_cache();

    /**
     * Read up to n_bytes from fd
     */
    std::string read_from_fd(int n_bytes);

    /**
     * Returns next item on _read_fd.
     * An item terminates in \r\n
     */
    std::string read_next_item();

private:
    int _read_fd;
    std::string _read_cache;
};

} // namespace raidriar

