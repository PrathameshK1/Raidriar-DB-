#pragma once

#include <string>
#include <unordered_map>
#include <functional>
#include <atomic>

namespace raidriar {

/**
 * HTTP Server for Raidriar Web API
 * Provides REST endpoints to interact with Raidriar.
 */

struct HttpRequest {
    std::string method;
    std::string path;
    std::string body;
    std::unordered_map<std::string, std::string> headers;
    std::unordered_map<std::string, std::string> queryParams;
};

struct HttpResponse {
    int statusCode = 200;
    std::string statusText = "OK";
    std::string contentType = "application/json";
    std::string body;
    std::unordered_map<std::string, std::string> headers;
    
    void setJson(const std::string& json) {
        contentType = "application/json";
        body = json;
    }
    
    void setHtml(const std::string& html) {
        contentType = "text/html; charset=utf-8";
        body = html;
    }
    
    void setError(int code, const std::string& message) {
        statusCode = code;
        statusText = message;
        body = R"({"error":")" + message + R"("})";
    }
    
    std::string serialize() const;
};

// HTTP server configuration
struct HttpServerConfig {
    size_t maxRequestSize = 1024 * 1024;  // 1MB
    int readTimeoutMs = 30000;             // 30 seconds
    int writeTimeoutMs = 30000;            // 30 seconds
    size_t maxConnections = 100;
};

// Start HTTP server asynchronously
void start_http_server_async(int port, const HttpServerConfig& config = HttpServerConfig{});

// Stop HTTP server
void stop_http_server();

// Check if HTTP server is running
bool is_http_server_running();

// Get HTTP server statistics
struct HttpStats {
    size_t totalRequests;
    size_t activeConnections;
    size_t errors;
};
HttpStats get_http_stats();

} // namespace raidriar
