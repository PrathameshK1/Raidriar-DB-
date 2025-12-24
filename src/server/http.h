#pragma once

#include <string>
#include <functional>
#include <unordered_map>

namespace raidriar {

/**
 * Simple HTTP server for frontend API communication.
 * Provides REST endpoints to interact with Raidriar.
 */
class HttpServer {
public:
    explicit HttpServer(int port);
    
    /**
     * Start the HTTP server (blocking)
     */
    void start();
    
    /**
     * Stop the HTTP server
     */
    void stop();

private:
    int _port;
    int _server_fd;
    bool _running;
    
    // HTTP request/response handling
    struct HttpRequest {
        std::string method;
        std::string path;
        std::unordered_map<std::string, std::string> headers;
        std::string body;
    };
    
    struct HttpResponse {
        int status_code;
        std::string status_text;
        std::string content_type;
        std::string body;
        std::unordered_map<std::string, std::string> headers;
    };
    
    HttpRequest parse_request(const std::string& raw);
    std::string build_response(const HttpResponse& res);
    HttpResponse route_request(const HttpRequest& req);
    
    // API handlers
    HttpResponse handle_exec(const HttpRequest& req);
    HttpResponse handle_keys(const HttpRequest& req);
    HttpResponse handle_stats(const HttpRequest& req);
    HttpResponse handle_benchmark(const HttpRequest& req);
    HttpResponse handle_commands(const HttpRequest& req);
    HttpResponse handle_cors_preflight(const HttpRequest& req);
    
    // Utility
    void add_cors_headers(HttpResponse& res);
};

/**
 * Start HTTP server in a new thread
 */
void start_http_server_async(int port);

} // namespace raidriar

