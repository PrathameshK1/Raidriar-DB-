#pragma once

#include <string>
#include <vector>
#include <memory>
#include <nlohmann/json.hpp>
#include "../utils/common.h"

namespace raidriar {

/**
 * RObject models all the types of responses Redis can give.
 * Based on RESP (Redis Serialization Protocol).
 */
class RObject {
public:
    virtual ~RObject() = default;
    virtual std::string prefix() = 0;
    virtual std::string serialize() = 0;
    virtual nlohmann::json toJson() = 0;
    virtual std::string getTypeName() = 0;
    static std::string CRLF;
};

class SimpleString : public RObject {
public:
    explicit SimpleString(const std::string& input) : str(input) {}
    
    std::string prefix() override { return "+"; }
    
    std::string serialize() override {
        return prefix() + str + CRLF;
    }
    
    nlohmann::json toJson() override {
        return str;
    }
    
    std::string getTypeName() override {
        return "string";
    }
    
private:
    std::string str;
};

class Error : public RObject {
public:
    explicit Error(const std::string& input) : str(input) {}
    
    std::string prefix() override { return "-"; }
    
    std::string serialize() override {
        return prefix() + str + CRLF;
    }
    
    nlohmann::json toJson() override {
        return str;
    }
    
    std::string getTypeName() override {
        return "error";
    }
    
private:
    std::string str;
};

class Integer : public RObject {
public:
    explicit Integer(int64_t input) : val(input) {}
    
    std::string prefix() override { return ":"; }
    
    std::string serialize() override {
        return prefix() + std::to_string(val) + CRLF;
    }
    
    nlohmann::json toJson() override {
        return val;
    }
    
    std::string getTypeName() override {
        return "integer";
    }
    
private:
    int64_t val;
};

class BulkString : public RObject {
public:
    explicit BulkString(const std::string& input) : str(input) {}
    
    std::string prefix() override { return "$"; }
    
    std::string serialize() override {
        return prefix() + std::to_string(str.size()) + CRLF + str + CRLF;
    }
    
    nlohmann::json toJson() override {
        return str;
    }
    
    std::string getTypeName() override {
        return "bulk";
    }
    
private:
    std::string str;
};

class NullString : public RObject {
public:
    NullString() : str("-1") {}
    
    std::string prefix() override { return "$"; }
    
    std::string serialize() override {
        return prefix() + str + CRLF;
    }
    
    nlohmann::json toJson() override {
        return nullptr;
    }
    
    std::string getTypeName() override {
        return "null";
    }
    
private:
    std::string str;
};

class Array : public RObject {
public:
    Array() = default;
    
    std::string prefix() override { return "*"; }
    
    std::string serialize() override {
        std::string res = prefix() + std::to_string(array.size()) + CRLF;
        for (const auto& it : array) {
            res += it->serialize();
        }
        return res;
    }
    
    nlohmann::json toJson() override {
        nlohmann::json arr = nlohmann::json::array();
        for (const auto& it : array) {
            arr.push_back(it->toJson());
        }
        return arr;
    }
    
    std::string getTypeName() override {
        return "array";
    }
    
    void add_element(std::unique_ptr<RObject> robj) {
        array.emplace_back(std::move(robj));
    }
    
    size_t size() const { return array.size(); }
    
    // Delete copy operations
    Array(const Array&) = delete;
    Array& operator=(const Array&) = delete;
    
    // Allow move operations
    Array(Array&&) = default;
    Array& operator=(Array&&) = default;
    
private:
    std::vector<std::unique_ptr<RObject>> array;
};

} // namespace raidriar
