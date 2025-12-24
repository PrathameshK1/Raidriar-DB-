#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>
#include "config.h"
#include <iostream>

namespace fs = std::filesystem;

namespace raidriar {

Config GlobalConfig;

bool read_config(const std::string& config_path) {
    fs::path search_path = config_path.empty() ? fs::current_path() : fs::path(config_path);
    
    // Try to find config.json in the specified or current directory
    fs::path config_file;
    
    if (fs::is_regular_file(search_path)) {
        config_file = search_path;
    } else {
        config_file = search_path / CONFIG_FILE;
        if (!fs::exists(config_file)) {
            // Also check in config/ subdirectory
            config_file = search_path / "config" / CONFIG_FILE;
        }
    }
    
    if (!fs::exists(config_file)) {
        std::cout << "Config file not found at: " << config_file << std::endl;
        return false;
    }

    try {
        std::ifstream config(config_file);
        if (!config.is_open()) {
            std::cout << "Unable to open config file: " << config_file << std::endl;
            return false;
        }

        nlohmann::json json = nlohmann::json::parse(config);

        if (json.contains("port")) {
            GlobalConfig.port = json["port"];
        }
        
        if (json.contains("snapshot_period")) {
            GlobalConfig.snapshot_period = json["snapshot_period"];
        }
        
        if (json.contains("http_port")) {
            GlobalConfig.http_port = json["http_port"];
        }
        
        if (json.contains("statefile")) {
            GlobalConfig.statefile = json["statefile"];
        }

        std::cout << "Config loaded successfully from: " << config_file << std::endl;
        return true;

    } catch (const std::exception& e) {
        std::cout << "Error parsing config: " << e.what() << std::endl;
        return false;
    }
}

} // namespace raidriar

