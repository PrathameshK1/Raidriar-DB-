#include <fstream>
#include <filesystem>
#include <mutex>
#include "store.h"
#include "../utils/config.h"

namespace raidriar {

RedisStore* RedisStore::_Instance = nullptr;
std::mutex RedisStore::_Instancemutex;
RedisStore::data_type RedisStore::data;
RedisStore::list_type RedisStore::list_data;

RedisStore& RedisStore::getInstance() {
    if (_Instance == nullptr) {
        std::lock_guard<std::mutex> lock(_Instancemutex);
        if (_Instance == nullptr) {
            _Instance = new RedisStore();
        }
    }
    return *_Instance;
}

void RedisStore::delInstance() {
    if (_Instance != nullptr) {
        std::lock_guard<std::mutex> lock(_Instancemutex);
        if (_Instance != nullptr) {
            _Instance->clear();
            delete _Instance;
            _Instance = nullptr;
        }
    }
}

void RedisStore::clear() {
    {
        std::unique_lock<std::shared_mutex> lock(_datamutex);
        data.clear();
    }
    {
        std::unique_lock<std::shared_mutex> lock(_listmutex);
        list_data.clear();
    }
}

void RedisStore::set(const std::string& key, const std::string& value, 
                     std::time_t expiry_epoch) {
    std::unique_lock<std::shared_mutex> lock(_datamutex);
    data[key] = {value, expiry_epoch};
}

static std::time_t now_epoch() {
    auto now = std::chrono::system_clock::now();
    return std::chrono::system_clock::to_time_t(now);
}

bool RedisStore::get(const std::string& key, std::string& value) const {
    bool remove_key = false;
    {
        std::shared_lock<std::shared_mutex> lock(_datamutex);
        auto it = data.find(key);
        if (it != data.end()) {
            if (it->second.expiry_epoch > now_epoch()) {
                value = it->second.val;
                return true;
            } else {
                remove_key = true;
            }
        }
    }
    if (remove_key) {
        std::unique_lock<std::shared_mutex> lock(_datamutex);
        data.erase(key);
    }
    return false;
}

bool RedisStore::exists(const std::string& key) const {
    std::string temp;
    bool in_data = get(key, temp);
    
    std::shared_lock<std::shared_mutex> lock(_listmutex);
    auto it = list_data.find(key);
    bool in_list_data = (it != list_data.end());
    
    return in_data || in_list_data;
}

int RedisStore::erase(const std::string& key) {
    {
        std::unique_lock<std::shared_mutex> lockdata(_datamutex);
        int in_data = data.erase(key);
        if (in_data) {
            return in_data;
        }
    }
    {
        std::unique_lock<std::shared_mutex> locklist(_listmutex);
        int in_list_data = list_data.erase(key);
        if (in_list_data) {
            return in_list_data;
        }
    }
    return 0;
}

int64_t RedisStore::incr(const std::string& key, bool reverse) {
    std::unique_lock<std::shared_mutex> lock(_datamutex);
    auto it = data.find(key);
    
    if (it != data.end() && it->second.expiry_epoch > now_epoch()) {
        int64_t int_val = std::stoll(it->second.val);
        int delta = reverse ? -1 : 1;
        it->second.val = std::to_string(int_val + delta);
        return int_val + delta;
    } else {
        data[key] = {reverse ? "-1" : "1", LONG_MAX};
        return reverse ? -1 : 1;
    }
}

int RedisStore::lpush(const std::string& key, const std::vector<std::string>& vals, 
                      bool reverse) {
    std::unique_lock<std::shared_mutex> lock(_listmutex);

    if (list_data.find(key) == list_data.end()) {
        list_data[key] = {};
    }

    for (const auto& val : vals) {
        if (reverse) {
            list_data[key].push_back(val);
        } else {
            list_data[key].push_front(val);
        }
    }

    return static_cast<int>(list_data[key].size());
}

std::vector<std::string> RedisStore::lrange(const std::string& key, int start, int end) {
    std::shared_lock<std::shared_mutex> lock(_listmutex);
    auto it = list_data.find(key);
    
    if (it == list_data.end()) {
        return {};
    }

    int size = static_cast<int>(it->second.size());
    
    if (start < 0) {
        start = size + start;
        if (start < 0) return {};
    }
    if (end < 0) {
        end = size + end;
        if (end < 0) return {};
    }
    if (end >= size) {
        end = size - 1;
    }
    if (start > end) {
        return {};
    }

    std::vector<std::string> res;
    for (int i = start; i <= end && i < size; i++) {
        res.push_back(it->second[i]);
    }
    return res;
}

std::vector<std::pair<std::string, std::string>> RedisStore::getAllKeys() const {
    std::vector<std::pair<std::string, std::string>> keys;
    
    {
        std::shared_lock<std::shared_mutex> lock(_datamutex);
        for (const auto& [key, entry] : data) {
            if (entry.expiry_epoch > now_epoch()) {
                keys.emplace_back(key, "string");
            }
        }
    }
    {
        std::shared_lock<std::shared_mutex> lock(_listmutex);
        for (const auto& [key, _] : list_data) {
            keys.emplace_back(key, "list");
        }
    }
    
    return keys;
}

RedisStore::Stats RedisStore::getStats() const {
    Stats stats{};
    
    {
        std::shared_lock<std::shared_mutex> lock(_datamutex);
        for (const auto& [_, entry] : data) {
            if (entry.expiry_epoch > now_epoch()) {
                stats.string_keys++;
                stats.total_items++;
            }
        }
    }
    {
        std::shared_lock<std::shared_mutex> lock(_listmutex);
        stats.list_keys = list_data.size();
        for (const auto& [_, list] : list_data) {
            stats.total_items += list.size();
        }
    }
    
    return stats;
}

void to_json(nlohmann::json& j, const ValueEntry& v) {
    j = nlohmann::json{{"val", v.val}, {"expiry_epoch", v.expiry_epoch}};
}

void from_json(const nlohmann::json& j, ValueEntry& v) {
    j.at("val").get_to(v.val);
    j.at("expiry_epoch").get_to(v.expiry_epoch);
}

bool RedisStore::dump() {
    try {
        nlohmann::json json;
        {
            std::shared_lock<std::shared_mutex> lockdata(_datamutex);
            std::shared_lock<std::shared_mutex> locklist(_listmutex);
            json["data"] = data;
            json["list_data"] = list_data;
        }
        
        std::filesystem::path current_path = std::filesystem::current_path();
        std::filesystem::path data_dir = current_path / "data";
        
        // Create data directory if it doesn't exist
        if (!std::filesystem::exists(data_dir)) {
            std::filesystem::create_directories(data_dir);
        }
        
        std::filesystem::path state = data_dir / STATEFILE;
        std::ofstream outputFile(state);
        outputFile << json.dump(4) << std::endl;
        return true;
        
    } catch (const std::exception& e) {
        std::cerr << "Dump failed: " << e.what() << std::endl;
        return false;
    }
}

bool RedisStore::restore() {
    try {
        std::unique_lock<std::shared_mutex> lockdata(_datamutex);
        std::unique_lock<std::shared_mutex> locklist(_listmutex);

        std::filesystem::path current_path = std::filesystem::current_path();
        
        // Try multiple locations for state file
        std::vector<std::filesystem::path> search_paths = {
            current_path / "data" / STATEFILE,
            current_path / STATEFILE
        };
        
        std::filesystem::path state;
        bool found = false;
        for (const auto& path : search_paths) {
            if (std::filesystem::exists(path)) {
                state = path;
                found = true;
                break;
            }
        }
        
        if (!found) {
            return false;
        }

        std::ifstream inputFile(state);
        nlohmann::json json = nlohmann::json::parse(inputFile);
        
        auto it_data = json.find("data");
        if (it_data != json.end()) {
            data = it_data.value();
        } else {
            throw RedisServerError("Could not find data map");
        }
        
        auto it_list_data = json.find("list_data");
        if (it_list_data != json.end()) {
            list_data = it_list_data.value();
        } else {
            throw RedisServerError("Could not find list_data map");
        }

        return true;
        
    } catch (const std::exception& e) {
        return false;
    }
}

} // namespace raidriar

