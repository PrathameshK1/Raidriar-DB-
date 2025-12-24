#include "http.h"
#include "../utils/common.h"
#include "../utils/config.h"
#include "../commands/commands.h"
#include "../core/store.h"
#include <nlohmann/json.hpp>
#include <thread>
#include <sstream>
#include <chrono>
#include <random>

namespace raidriar {

HttpServer::HttpServer(int port) : _port(port), _server_fd(-1), _running(false) {}

void HttpServer::start() {
#ifdef _WIN32
    _server_fd = static_cast<int>(socket(AF_INET, SOCK_STREAM, 0));
#else
    _server_fd = socket(AF_INET, SOCK_STREAM, 0);
#endif
    if (_server_fd < 0) {
        die("HTTP socket");
    }
    
    int reuse = 1;
#ifdef _WIN32
    setsockopt(_server_fd, SOL_SOCKET, SO_REUSEADDR, 
               reinterpret_cast<const char*>(&reuse), sizeof(reuse));
#else
    setsockopt(_server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
#endif
    
    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(_port);
    addr.sin_addr.s_addr = INADDR_ANY;
    
    if (bind(_server_fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        die("HTTP bind");
    }
    
    if (listen(_server_fd, SOMAXCONN) < 0) {
        die("HTTP listen");
    }
    
    std::cout << "HTTP API server listening on port: " << _port << std::endl;
    _running = true;
    
    while (_running) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
#ifdef _WIN32
        int client_fd = static_cast<int>(accept(_server_fd, (struct sockaddr*)&client_addr, &client_len));
#else
        int client_fd = accept(_server_fd, (struct sockaddr*)&client_addr, &client_len);
#endif
        
        if (client_fd < 0) continue;
        
        // Handle request in a new thread
        std::thread([this, client_fd]() {
            std::string raw_request;
            char buffer[4096];
            
            // Read until we have the full headers
            while (true) {
#ifdef _WIN32
                int bytes = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
#else
                ssize_t bytes = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
#endif
                if (bytes <= 0) break;
                
                buffer[bytes] = '\0';
                raw_request += buffer;
                
                // Check if we have the complete headers
                size_t header_end = raw_request.find("\r\n\r\n");
                if (header_end != std::string::npos) {
                    // Parse Content-Length from headers
                    size_t content_length = 0;
                    size_t cl_pos = raw_request.find("Content-Length:");
                    if (cl_pos == std::string::npos) {
                        cl_pos = raw_request.find("content-length:");
                    }
                    if (cl_pos != std::string::npos && cl_pos < header_end) {
                        size_t value_start = cl_pos + 15; // length of "Content-Length:"
                        size_t value_end = raw_request.find("\r\n", value_start);
                        std::string cl_value = raw_request.substr(value_start, value_end - value_start);
                        // Trim whitespace
                        while (!cl_value.empty() && cl_value[0] == ' ') cl_value.erase(0, 1);
                        content_length = std::stoul(cl_value);
                    }
                    
                    // Calculate how much body we have
                    size_t body_start = header_end + 4;
                    size_t body_received = raw_request.length() - body_start;
                    
                    // Read remaining body if needed
                    while (body_received < content_length) {
#ifdef _WIN32
                        int more_bytes = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
#else
                        ssize_t more_bytes = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
#endif
                        if (more_bytes <= 0) break;
                        buffer[more_bytes] = '\0';
                        raw_request += buffer;
                        body_received += more_bytes;
                    }
                    break;
                }
            }
            
            if (!raw_request.empty()) {
                HttpRequest req = parse_request(raw_request);
                HttpResponse res = route_request(req);
                std::string response = build_response(res);
                
                send(client_fd, response.c_str(), static_cast<int>(response.size()), 0);
            }
            
            CLOSE_SOCKET(client_fd);
        }).detach();
    }
}

void HttpServer::stop() {
    _running = false;
    if (_server_fd >= 0) {
        CLOSE_SOCKET(_server_fd);
    }
}

HttpServer::HttpRequest HttpServer::parse_request(const std::string& raw) {
    HttpRequest req;
    
    // Find the end of headers (double CRLF)
    size_t header_end = raw.find("\r\n\r\n");
    if (header_end == std::string::npos) {
        header_end = raw.find("\n\n"); // Fallback for non-standard clients
        if (header_end == std::string::npos) {
            header_end = raw.length();
        }
    }
    
    std::string headers_section = raw.substr(0, header_end);
    std::istringstream stream(headers_section);
    std::string line;
    
    // Parse request line
    if (std::getline(stream, line)) {
        // Remove trailing \r if present
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        std::istringstream request_line(line);
        request_line >> req.method >> req.path;
    }
    
    // Parse headers
    while (std::getline(stream, line)) {
        // Remove trailing \r if present
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty()) break;
        
        size_t colon = line.find(':');
        if (colon != std::string::npos) {
            std::string key = line.substr(0, colon);
            std::string value = line.substr(colon + 1);
            // Trim leading whitespace from value
            while (!value.empty() && (value[0] == ' ' || value[0] == '\t')) {
                value.erase(0, 1);
            }
            req.headers[key] = value;
        }
    }
    
    // Extract body (everything after the header separator)
    if (header_end < raw.length()) {
        size_t body_start = header_end + 4; // Skip \r\n\r\n
        if (raw.substr(header_end, 2) == "\n\n") {
            body_start = header_end + 2; // Skip \n\n
        }
        if (body_start < raw.length()) {
            req.body = raw.substr(body_start);
        }
    }
    
    return req;
}

std::string HttpServer::build_response(const HttpResponse& res) {
    std::ostringstream response;
    response << "HTTP/1.1 " << res.status_code << " " << res.status_text << "\r\n";
    response << "Content-Type: " << res.content_type << "\r\n";
    response << "Content-Length: " << res.body.size() << "\r\n";
    
    for (const auto& [key, value] : res.headers) {
        response << key << ": " << value << "\r\n";
    }
    
    response << "\r\n";
    response << res.body;
    
    return response.str();
}

void HttpServer::add_cors_headers(HttpResponse& res) {
    res.headers["Access-Control-Allow-Origin"] = "*";
    res.headers["Access-Control-Allow-Methods"] = "GET, POST, OPTIONS";
    res.headers["Access-Control-Allow-Headers"] = "Content-Type";
}

HttpServer::HttpResponse HttpServer::route_request(const HttpRequest& req) {
    HttpResponse res;
    res.content_type = "application/json";
    add_cors_headers(res);
    
    // Handle CORS preflight
    if (req.method == "OPTIONS") {
        return handle_cors_preflight(req);
    }
    
    // Route to appropriate handler
    if (req.path == "/api/exec" && req.method == "POST") {
        return handle_exec(req);
    } else if (req.path == "/api/keys" && req.method == "GET") {
        return handle_keys(req);
    } else if (req.path == "/api/stats" && req.method == "GET") {
        return handle_stats(req);
    } else if (req.path == "/api/benchmark" && req.method == "POST") {
        return handle_benchmark(req);
    } else if (req.path == "/api/commands" && req.method == "GET") {
        return handle_commands(req);
    } else {
        res.status_code = 404;
        res.status_text = "Not Found";
        res.body = R"({"error": "Endpoint not found"})";
    }
    
    return res;
}

HttpServer::HttpResponse HttpServer::handle_cors_preflight(const HttpRequest& /*req*/) {
    HttpResponse res;
    res.status_code = 204;
    res.status_text = "No Content";
    res.content_type = "text/plain";
    res.body = "";
    add_cors_headers(res);
    return res;
}

HttpServer::HttpResponse HttpServer::handle_exec(const HttpRequest& req) {
    HttpResponse res;
    res.content_type = "application/json";
    add_cors_headers(res);
    
    try {
        nlohmann::json input = nlohmann::json::parse(req.body);
        
        if (!input.contains("command") || !input["command"].is_string()) {
            res.status_code = 400;
            res.status_text = "Bad Request";
            res.body = R"({"error": "Missing 'command' field"})";
            return res;
        }
        
        std::string command_str = input["command"];
        
        // Parse command string into tokens
        std::vector<std::string> tokens;
        bool in_quotes = false;
        std::string current_token;
        
        for (char c : command_str) {
            if (c == '"') {
                in_quotes = !in_quotes;
            } else if (c == ' ' && !in_quotes) {
                if (!current_token.empty()) {
                    tokens.push_back(current_token);
                    current_token.clear();
                }
            } else {
                current_token += c;
            }
        }
        if (!current_token.empty()) {
            tokens.push_back(current_token);
        }
        
        if (tokens.empty()) {
            res.status_code = 400;
            res.status_text = "Bad Request";
            res.body = R"({"error": "Empty command"})";
            return res;
        }
        
        // Convert command to lowercase
        tokens[0] = to_lower(tokens[0]);
        
        // Check if command exists
        if (!command_exists(tokens[0])) {
            res.status_code = 400;
            res.status_text = "Bad Request";
            nlohmann::json err;
            err["error"] = "Unknown command: " + tokens[0];
            res.body = err.dump();
            return res;
        }
        
        // Execute command
        redis_func_type func = get_redis_func(tokens[0]);
        auto result = func(tokens);
        std::string resp_output = result->serialize();
        
        // Parse RESP response for JSON output
        nlohmann::json output;
        output["raw"] = resp_output;
        output["command"] = command_str;
        
        // Simple parsing of RESP for display
        if (!resp_output.empty()) {
            char type = resp_output[0];
            std::string content = resp_output.substr(1);
            // Remove trailing CRLF
            while (!content.empty() && (content.back() == '\r' || content.back() == '\n')) {
                content.pop_back();
            }
            
            switch (type) {
                case '+': // Simple string
                    output["type"] = "string";
                    output["value"] = content;
                    break;
                case '-': // Error
                    output["type"] = "error";
                    output["value"] = content;
                    break;
                case ':': // Integer
                    output["type"] = "integer";
                    output["value"] = std::stoll(content);
                    break;
                case '$': // Bulk string
                    output["type"] = "bulk";
                    if (content == "-1") {
                        output["value"] = nullptr;
                    } else {
                        // Extract actual string after length
                        size_t crlf = content.find("\r\n");
                        if (crlf != std::string::npos) {
                            output["value"] = content.substr(crlf + 2);
                        } else {
                            output["value"] = content;
                        }
                    }
                    break;
                case '*': // Array
                    output["type"] = "array";
                    output["value"] = resp_output; // Return raw for arrays
                    break;
                default:
                    output["type"] = "unknown";
                    output["value"] = resp_output;
            }
        }
        
        res.status_code = 200;
        res.status_text = "OK";
        res.body = output.dump();
        
    } catch (const std::exception& e) {
        res.status_code = 500;
        res.status_text = "Internal Server Error";
        nlohmann::json err;
        err["error"] = e.what();
        res.body = err.dump();
    }
    
    return res;
}

HttpServer::HttpResponse HttpServer::handle_keys(const HttpRequest& /*req*/) {
    HttpResponse res;
    res.content_type = "application/json";
    add_cors_headers(res);
    
    try {
        auto keys = RedisStore::getInstance().getAllKeys();
        nlohmann::json output;
        output["keys"] = nlohmann::json::array();
        
        for (const auto& [key, type] : keys) {
            nlohmann::json key_obj;
            key_obj["key"] = key;
            key_obj["type"] = type;
            
            // Get value preview
            if (type == "string") {
                std::string value;
                if (RedisStore::getInstance().get(key, value)) {
                    key_obj["value"] = value.substr(0, 100); // Truncate for preview
                }
            } else if (type == "list") {
                auto values = RedisStore::getInstance().lrange(key, 0, 4);
                key_obj["preview"] = values;
                key_obj["length"] = RedisStore::getInstance().lrange(key, 0, -1).size();
            }
            
            output["keys"].push_back(key_obj);
        }
        
        res.status_code = 200;
        res.status_text = "OK";
        res.body = output.dump();
        
    } catch (const std::exception& e) {
        res.status_code = 500;
        res.status_text = "Internal Server Error";
        nlohmann::json err;
        err["error"] = e.what();
        res.body = err.dump();
    }
    
    return res;
}

HttpServer::HttpResponse HttpServer::handle_stats(const HttpRequest& /*req*/) {
    HttpResponse res;
    res.content_type = "application/json";
    add_cors_headers(res);
    
    try {
        auto stats = RedisStore::getInstance().getStats();
        
        nlohmann::json output;
        output["string_keys"] = stats.string_keys;
        output["list_keys"] = stats.list_keys;
        output["total_items"] = stats.total_items;
        output["port"] = GlobalConfig.port;
        output["http_port"] = GlobalConfig.http_port;
        output["version"] = "1.0.0";
        
        res.status_code = 200;
        res.status_text = "OK";
        res.body = output.dump();
        
    } catch (const std::exception& e) {
        res.status_code = 500;
        res.status_text = "Internal Server Error";
        nlohmann::json err;
        err["error"] = e.what();
        res.body = err.dump();
    }
    
    return res;
}

HttpServer::HttpResponse HttpServer::handle_benchmark(const HttpRequest& req) {
    HttpResponse res;
    res.content_type = "application/json";
    add_cors_headers(res);
    
    try {
        nlohmann::json input = nlohmann::json::parse(req.body);
        
        std::string operation = input.value("operation", "set");
        int iterations = input.value("iterations", 10000);
        int payload_size = input.value("payload_size", 100);
        
        // Generate random payload
        std::string payload(payload_size, 'x');
        std::random_device rd;
        std::mt19937 gen(rd());
        for (char& c : payload) {
            c = 'a' + (gen() % 26);
        }
        
        std::vector<double> latencies;
        latencies.reserve(iterations);
        
        auto total_start = std::chrono::high_resolution_clock::now();
        
        for (int i = 0; i < iterations; i++) {
            std::string key = "bench_key_" + std::to_string(i);
            
            auto op_start = std::chrono::high_resolution_clock::now();
            
            if (operation == "set") {
                RedisStore::getInstance().set(key, payload);
            } else if (operation == "get") {
                std::string value;
                RedisStore::getInstance().get(key, value);
            } else if (operation == "incr") {
                RedisStore::getInstance().set(key, "0");
                RedisStore::getInstance().incr(key);
            } else if (operation == "lpush") {
                RedisStore::getInstance().lpush(key, {payload});
            }
            
            auto op_end = std::chrono::high_resolution_clock::now();
            double latency_us = std::chrono::duration<double, std::micro>(op_end - op_start).count();
            latencies.push_back(latency_us);
        }
        
        auto total_end = std::chrono::high_resolution_clock::now();
        double total_time_s = std::chrono::duration<double>(total_end - total_start).count();
        
        // Calculate statistics
        std::sort(latencies.begin(), latencies.end());
        
        double ops_per_sec = iterations / total_time_s;
        double avg_latency = 0;
        for (double l : latencies) avg_latency += l;
        avg_latency /= latencies.size();
        
        double p50 = latencies[latencies.size() * 50 / 100];
        double p95 = latencies[latencies.size() * 95 / 100];
        double p99 = latencies[latencies.size() * 99 / 100];
        double min_latency = latencies.front();
        double max_latency = latencies.back();
        
        // Clean up benchmark keys
        for (int i = 0; i < iterations; i++) {
            RedisStore::getInstance().erase("bench_key_" + std::to_string(i));
        }
        
        nlohmann::json output;
        output["operation"] = operation;
        output["iterations"] = iterations;
        output["payload_size"] = payload_size;
        output["total_time_s"] = total_time_s;
        output["ops_per_sec"] = ops_per_sec;
        output["latency_us"] = {
            {"avg", avg_latency},
            {"min", min_latency},
            {"max", max_latency},
            {"p50", p50},
            {"p95", p95},
            {"p99", p99}
        };
        
        res.status_code = 200;
        res.status_text = "OK";
        res.body = output.dump();
        
    } catch (const std::exception& e) {
        res.status_code = 500;
        res.status_text = "Internal Server Error";
        nlohmann::json err;
        err["error"] = e.what();
        res.body = err.dump();
    }
    
    return res;
}

HttpServer::HttpResponse HttpServer::handle_commands(const HttpRequest& /*req*/) {
    HttpResponse res;
    res.content_type = "application/json";
    add_cors_headers(res);
    
    try {
        auto commands = get_all_commands();
        
        nlohmann::json output;
        output["commands"] = commands;
        
        res.status_code = 200;
        res.status_text = "OK";
        res.body = output.dump();
        
    } catch (const std::exception& e) {
        res.status_code = 500;
        res.status_text = "Internal Server Error";
        nlohmann::json err;
        err["error"] = e.what();
        res.body = err.dump();
    }
    
    return res;
}

void start_http_server_async(int port) {
    std::thread([port]() {
        HttpServer server(port);
        server.start();
    }).detach();
}

} // namespace raidriar
