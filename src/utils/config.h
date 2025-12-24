#pragma once

#include <string>

#define CONFIG_FILE "config.json"

namespace raidriar {

struct Config {
    int port = 2000;
    std::string statefile = "state.json";
    int snapshot_period = 5; // minutes
    int http_port = 8080;    // HTTP API port for frontend
};

extern Config GlobalConfig;

bool read_config(const std::string& config_path = "");

} // namespace raidriar

