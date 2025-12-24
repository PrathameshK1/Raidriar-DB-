#include "parser.h"

namespace raidriar {

std::string RESPParser::read_from_fd(int n_bytes) {
    std::vector<char> buf(n_bytes);
#ifdef _WIN32
    int bytesRead = recv(_read_fd, buf.data(), n_bytes, 0);
#else
    ssize_t bytesRead = recv(_read_fd, buf.data(), n_bytes, 0);
#endif
    if (bytesRead <= 0) {
        throw SysCallFailure("recv failed!");
    }
    return std::string(buf.data(), bytesRead);
}

bool RESPParser::_cache_has_valid_item(std::string& item) {
    for (size_t i = 0; i < _read_cache.length(); i++) {
        item += _read_cache[i];

        if (item.length() >= 2 &&
            item[item.length() - 2] == '\r' &&
            item[item.length() - 1] == '\n') {
            _read_cache = _read_cache.substr(i + 1);
            return true;
        }
    }
    return false;
}

void RESPParser::_update_cache() {
    _read_cache = read_from_fd(READ_CACHE_MAX);
}

std::string RESPParser::read_next_item() {
    std::string item = "";

    while (!_cache_has_valid_item(item)) {
        if (item.length() > ITEM_LEN_MAX) {
            throw IncorrectProtocol("item length too big!");
        }
        _update_cache();
    }

    return item;
}

bool RESPParser::_validate_array_size(const std::string& size_item) {
    size_t len = size_item.length();
    
    if (len < 4) return false;
    if (size_item[0] != '*') return false;
    if (size_item[len - 1] != '\n' || size_item[len - 2] != '\r') return false;
    
    for (size_t i = 1; i <= len - 3; i++) {
        if (size_item[i] < '0' || size_item[i] > '9') {
            return false;
        }
    }
    return true;
}

bool RESPParser::_validate_bstr_size(const std::string& size_item) {
    size_t len = size_item.length();
    
    if (len < 4) return false;
    if (size_item[0] != '$') return false;
    if (size_item[len - 1] != '\n' || size_item[len - 2] != '\r') return false;
    
    for (size_t i = 1; i <= len - 3; i++) {
        if (size_item[i] < '0' || size_item[i] > '9') {
            return false;
        }
    }
    return true;
}

bool RESPParser::_validate_crlf(const std::string& bstr) {
    size_t len = bstr.length();
    if (len < 2) return false;
    return bstr[len - 2] == '\r' && bstr[len - 1] == '\n';
}

std::vector<std::string> RESPParser::read_new_request() {
    // Assumes each RESP request is an array of bulk strings

    std::string arr_size_item = read_next_item();
    if (!_validate_array_size(arr_size_item)) {
        throw IncorrectProtocol("Bad array size");
    }
    int size = std::stoi(arr_size_item.substr(1, arr_size_item.length() - 3));

    std::vector<std::string> req(size);

    for (int i = 0; i < size; i++) {
        std::string bstr_size_item = read_next_item();
        if (!_validate_bstr_size(bstr_size_item)) {
            throw IncorrectProtocol("Bad bulk string size");
        }
        int bstr_size = std::stoi(bstr_size_item.substr(1, bstr_size_item.length() - 3));

        if (bstr_size == -1) {
            req[i] = NULL_BULK_STRING;
            continue;
        }
        if (bstr_size < -1) {
            throw IncorrectProtocol("Bulk string size < -1");
        }

        std::string bstr_item = read_next_item();
        if (!_validate_crlf(bstr_item)) {
            throw IncorrectProtocol("Bulk string not terminated by CRLF");
        }

        std::string bstr = bstr_item.substr(0, bstr_item.length() - 2);
        if (static_cast<int>(bstr.length()) != bstr_size) {
            throw IncorrectProtocol("Bulk string size does not match");
        }

        req[i] = bstr;
    }

    return req;
}

} // namespace raidriar
