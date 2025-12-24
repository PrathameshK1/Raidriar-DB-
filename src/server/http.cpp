#include "http.h"
#include "../utils/common.h"
#include "../utils/config.h"
#include "../utils/logger.h"
#include "../utils/thread_pool.h"
#include "../utils/signal_handler.h"
#include "../commands/commands.h"
#include "../core/store.h"
#include <thread>
#include <sstream>
#include <fstream>
#include <filesystem>
#include <chrono>
#include <atomic>
#include <nlohmann/json.hpp>

namespace raidriar {

// HTTP server state
static std::atomic<bool> g_httpRunning{false};
static std::atomic<size_t> g_httpRequests{0};
static std::atomic<size_t> g_httpConnections{0};
static std::atomic<size_t> g_httpErrors{0};
static int g_httpServerFd = -1;
static HttpServerConfig g_httpConfig;

std::string HttpResponse::serialize() const {
    std::ostringstream oss;
    oss << "HTTP/1.1 " << statusCode << " " << statusText << "\r\n";
    oss << "Content-Type: " << contentType << "\r\n";
    oss << "Content-Length: " << body.size() << "\r\n";
    oss << "Connection: close\r\n";
    oss << "Access-Control-Allow-Origin: *\r\n";
    oss << "Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS\r\n";
    oss << "Access-Control-Allow-Headers: Content-Type\r\n";
    
    for (const auto& [key, value] : headers) {
        oss << key << ": " << value << "\r\n";
    }
    
    oss << "\r\n";
    oss << body;
    return oss.str();
}

static bool set_socket_timeout(int fd, int timeoutMs) {
#ifdef _WIN32
    DWORD timeout = timeoutMs;
    return setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, 
                      reinterpret_cast<const char*>(&timeout), sizeof(timeout)) == 0 &&
           setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, 
                      reinterpret_cast<const char*>(&timeout), sizeof(timeout)) == 0;
#else
    struct timeval tv;
    tv.tv_sec = timeoutMs / 1000;
    tv.tv_usec = (timeoutMs % 1000) * 1000;
    return setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) == 0 &&
           setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv)) == 0;
#endif
}

static HttpRequest parse_request(int client_fd) {
    HttpRequest req;
    std::string buffer;
    char chunk[8192];
    size_t totalRead = 0;
    size_t contentLength = 0;
    size_t headerEndPos = 0;
    
    // Set socket receive timeout for reading body
#ifdef _WIN32
    DWORD timeout = 5000; // 5 seconds
    setsockopt(client_fd, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeout, sizeof(timeout));
#else
    struct timeval tv;
    tv.tv_sec = 5;
    tv.tv_usec = 0;
    setsockopt(client_fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
#endif
    
    // Read until we have complete headers AND body
    int retryCount = 0;
    const int maxRetries = 50; // 50 * 100ms = 5 seconds max wait
    
    while (totalRead < g_httpConfig.maxRequestSize && retryCount < maxRetries) {
#ifdef _WIN32
        int bytesRead = recv(client_fd, chunk, sizeof(chunk) - 1, 0);
        if (bytesRead < 0) {
            int err = WSAGetLastError();
            if (err == WSAEWOULDBLOCK || err == WSAETIMEDOUT) {
                // Timeout but we might still need more data
                if (headerEndPos > 0 && contentLength > 0) {
                    size_t currentBodySize = buffer.size() - headerEndPos;
                    if (currentBodySize < contentLength) {
                        // Need more body data, wait and retry
                        retryCount++;
                        std::this_thread::sleep_for(std::chrono::milliseconds(100));
                        continue;
                    }
                }
                // Either no headers yet or no body expected
                if (buffer.empty()) return req;
                break;
            }
            // Real error
            LOG_DEBUG("recv error: ", err);
            if (buffer.empty()) return req;
            break;
        }
#else
        ssize_t bytesRead = recv(client_fd, chunk, sizeof(chunk) - 1, 0);
#endif
        
        if (bytesRead == 0) {
            // Connection closed
            if (buffer.empty()) return req;
            break;
        }
        
        if (bytesRead < 0) {
            // Error on non-Windows
            if (buffer.empty()) return req;
            break;
        }
        
        retryCount = 0; // Reset retry count on successful read
        
        chunk[bytesRead] = '\0';
        buffer.append(chunk, bytesRead);
        totalRead += bytesRead;
        
        // Check for end of headers if we haven't found it yet
        if (headerEndPos == 0) {
            size_t pos = buffer.find("\r\n\r\n");
            if (pos != std::string::npos) {
                headerEndPos = pos + 4;
                
                // Parse Content-Length from headers early
                std::string headerStr = buffer.substr(0, headerEndPos);
                size_t clPos = headerStr.find("Content-Length:");
                if (clPos == std::string::npos) {
                    clPos = headerStr.find("content-length:");
                }
                if (clPos != std::string::npos) {
                    size_t lineEnd = headerStr.find("\r\n", clPos);
                    if (lineEnd != std::string::npos) {
                        std::string clValue = headerStr.substr(clPos + 15, lineEnd - clPos - 15);
                        // Trim whitespace
                        size_t start = clValue.find_first_not_of(" \t");
                        if (start != std::string::npos) {
                            clValue = clValue.substr(start);
                        }
                        try {
                            contentLength = std::stoul(clValue);
                        } catch (...) {}
                    }
                }
            }
        }
        
        // If we have headers and full body, we're done
        if (headerEndPos > 0) {
            size_t currentBodySize = buffer.size() - headerEndPos;
            if (currentBodySize >= contentLength) {
                break;
            }
        }
    }
    
    if (buffer.empty()) {
        return req;
    }
    
    // Parse request line
    std::istringstream iss(buffer);
    std::string line;
    
    if (std::getline(iss, line)) {
        // Remove \r if present
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        
        std::istringstream lineStream(line);
        std::string path, version;
        lineStream >> req.method >> path >> version;
        
        // Parse query parameters
        size_t queryPos = path.find('?');
        if (queryPos != std::string::npos) {
            std::string queryString = path.substr(queryPos + 1);
            req.path = path.substr(0, queryPos);
            
            std::istringstream queryStream(queryString);
            std::string param;
            while (std::getline(queryStream, param, '&')) {
                size_t eqPos = param.find('=');
                if (eqPos != std::string::npos) {
                    req.queryParams[param.substr(0, eqPos)] = param.substr(eqPos + 1);
                }
            }
        } else {
            req.path = path;
        }
    }
    
    // Parse headers
    while (std::getline(iss, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty()) break;
        
        size_t colonPos = line.find(':');
        if (colonPos != std::string::npos) {
            std::string key = line.substr(0, colonPos);
            std::string value = line.substr(colonPos + 1);
            // Trim leading spaces from value
            size_t start = value.find_first_not_of(' ');
            if (start != std::string::npos) {
                value = value.substr(start);
            }
            // Convert key to lowercase for case-insensitive lookup
            std::transform(key.begin(), key.end(), key.begin(), ::tolower);
            req.headers[key] = value;
            
            if (key == "content-length") {
                try {
                    contentLength = std::stoul(value);
                } catch (...) {
                    contentLength = 0;
                }
            }
        }
    }
    
    // Get body from buffer (after headers)
    if (headerEndPos > 0 && headerEndPos < buffer.size()) {
        req.body = buffer.substr(headerEndPos);
        // Truncate to content length if needed
        if (contentLength > 0 && req.body.size() > contentLength) {
            req.body.resize(contentLength);
        }
    }
    
    LOG_DEBUG("HTTP Parse: method=", req.method, " path=", req.path, 
              " contentLength=", contentLength, " bodySize=", req.body.size(),
              " body=", req.body.substr(0, std::min(req.body.size(), size_t(50))));
    
    return req;
}

static void send_response(int client_fd, const HttpResponse& response) {
    std::string data = response.serialize();
    size_t totalSent = 0;
    
    while (totalSent < data.size()) {
        size_t remaining = data.size() - totalSent;
#ifdef _WIN32
        int sent = send(client_fd, data.c_str() + totalSent, static_cast<int>(remaining), 0);
#else
        ssize_t sent = send(client_fd, data.c_str() + totalSent, remaining, 0);
#endif
        if (sent <= 0) break;
        totalSent += sent;
    }
}

// C++17 compatible ends_with helper
static bool endsWith(const std::string& str, const std::string& suffix) {
    if (suffix.size() > str.size()) return false;
    return str.compare(str.size() - suffix.size(), suffix.size(), suffix) == 0;
}

static std::string get_mime_type(const std::string& path) {
    if (endsWith(path, ".html")) return "text/html; charset=utf-8";
    if (endsWith(path, ".css")) return "text/css; charset=utf-8";
    if (endsWith(path, ".js")) return "application/javascript; charset=utf-8";
    if (endsWith(path, ".json")) return "application/json";
    if (endsWith(path, ".png")) return "image/png";
    if (endsWith(path, ".jpg") || endsWith(path, ".jpeg")) return "image/jpeg";
    if (endsWith(path, ".svg")) return "image/svg+xml";
    if (endsWith(path, ".ico")) return "image/x-icon";
    return "application/octet-stream";
}

static HttpResponse handle_static_file(const std::string& path) {
    HttpResponse response;
    
    std::filesystem::path basePath = std::filesystem::current_path() / "frontend";
    std::filesystem::path filePath = basePath;
    
    if (path == "/" || path.empty()) {
        filePath = basePath / "index.html";
    } else {
        // Remove leading slash and prevent directory traversal
        std::string safePath = path.substr(1);
        if (safePath.find("..") != std::string::npos) {
            response.setError(403, "Forbidden");
            return response;
        }
        filePath = basePath / safePath;
    }
    
    if (!std::filesystem::exists(filePath)) {
        response.setError(404, "Not Found");
        return response;
    }
    
    std::ifstream file(filePath, std::ios::binary);
    if (!file) {
        response.setError(500, "Internal Server Error");
        return response;
    }
    
    std::ostringstream oss;
    oss << file.rdbuf();
    response.body = oss.str();
    response.contentType = get_mime_type(filePath.string());
    
    return response;
}

static HttpResponse handle_api_exec(const HttpRequest& req) {
    HttpResponse response;
    
    try {
        nlohmann::json jsonReq = nlohmann::json::parse(req.body);
        
        std::string command;
        if (jsonReq.contains("command")) {
            command = jsonReq["command"].get<std::string>();
        } else {
            response.setError(400, "Missing 'command' field");
            return response;
        }
        
        // Parse command into tokens
        std::vector<std::string> tokens;
        std::istringstream iss(command);
        std::string token;
        bool inQuotes = false;
        std::string current;
        
        for (char c : command) {
            if (c == '"') {
                inQuotes = !inQuotes;
            } else if (c == ' ' && !inQuotes) {
                if (!current.empty()) {
                    tokens.push_back(current);
                    current.clear();
                }
            } else {
                current += c;
            }
        }
        if (!current.empty()) {
            tokens.push_back(current);
        }
        
        if (tokens.empty()) {
            response.setError(400, "Empty command");
            return response;
        }
        
        // Execute command
        std::string cmd = to_lower(tokens[0]);
        auto redis_func = get_redis_func(cmd);
        
        if (!redis_func) {
            nlohmann::json result;
            result["error"] = "Unknown command: " + cmd;
            response.setJson(result.dump());
            return response;
        }
        
        auto output = redis_func(tokens);
        
        nlohmann::json result;
        result["result"] = output->toJson();
        result["type"] = output->getTypeName();
        response.setJson(result.dump());
        
    } catch (const nlohmann::json::exception& e) {
        response.setError(400, std::string("JSON parse error: ") + e.what());
    } catch (const std::exception& e) {
        response.setError(500, e.what());
    }
    
    return response;
}

static HttpResponse handle_api_stats(const HttpRequest&) {
    HttpResponse response;
    
    auto stats = Store::getInstance().getStats();
    nlohmann::json j;
    to_json(j, stats);
    
    // Add HTTP stats
    j["http_requests"] = g_httpRequests.load();
    j["http_connections"] = g_httpConnections.load();
    j["http_errors"] = g_httpErrors.load();
    
    // Add thread pool stats
    j["client_pool_active"] = getClientThreadPool().getActiveThreads();
    j["client_pool_queue"] = getClientThreadPool().getQueueSize();
    j["tasks_completed"] = getClientThreadPool().getTasksCompleted();
    
    response.setJson(j.dump());
    return response;
}

static HttpResponse handle_api_keys(const HttpRequest&) {
    HttpResponse response;
    
    auto keys = Store::getInstance().keys("*");
    nlohmann::json result = nlohmann::json::array();
    
    for (const auto& key : keys) {
        nlohmann::json keyObj;
        keyObj["key"] = key;
        keyObj["type"] = Store::getInstance().type(key);
        result.push_back(keyObj);
    }
    
    response.setJson(result.dump());
    return response;
}

static HttpResponse handle_api_benchmark(const HttpRequest& req) {
    HttpResponse response;
    
    try {
        LOG_INFO("Benchmark request received");
        nlohmann::json jsonReq = nlohmann::json::parse(req.body);
        
        std::string operation = jsonReq.value("operation", "set");
        int iterations = jsonReq.value("iterations", 10000);
        int payloadSize = jsonReq.value("payload_size", 10);
        
        // Limit iterations for safety - cap at 100k to prevent crashes
        iterations = std::min(iterations, 100000);
        payloadSize = std::min(payloadSize, 1000);
        
        LOG_INFO("Running benchmark: ", operation, " x ", iterations, " (payload: ", payloadSize, " bytes)");
        
        std::string payload(payloadSize, 'x');
        auto& store = Store::getInstance();
        
        // Use heap allocation for latencies to avoid stack issues
        std::vector<double>* latencies = new std::vector<double>();
        latencies->reserve(iterations);
        
        auto start = std::chrono::high_resolution_clock::now();
        
        for (int i = 0; i < iterations; ++i) {
            std::string key = "bench:" + std::to_string(i);
            auto opStart = std::chrono::high_resolution_clock::now();
            
            try {
                if (operation == "set") {
                    store.set(key, payload);
                } else if (operation == "get") {
                    std::string value;
                    store.get(key, value);
                } else if (operation == "incr") {
                    try { store.incr(key); } catch (...) {}
                } else if (operation == "lpush") {
                    store.lpush(key, {payload});
                }
            } catch (...) {
                // Ignore individual operation errors
            }
            
            auto opEnd = std::chrono::high_resolution_clock::now();
            latencies->push_back(std::chrono::duration<double, std::micro>(opEnd - opStart).count());
        }
        
        auto end = std::chrono::high_resolution_clock::now();
        double totalMs = std::chrono::duration<double, std::milli>(end - start).count();
        
        // Sort latencies for percentiles
        std::sort(latencies->begin(), latencies->end());
        
        double p50 = (*latencies)[iterations * 50 / 100];
        double p95 = (*latencies)[iterations * 95 / 100];
        double p99 = (*latencies)[iterations * 99 / 100];
        double avg = 0;
        for (double l : *latencies) avg += l;
        avg /= iterations;
        
        delete latencies; // Clean up
        
        nlohmann::json result;
        result["operation"] = operation;
        result["iterations"] = iterations;
        result["total_time_ms"] = totalMs;
        result["ops_per_sec"] = (iterations / totalMs) * 1000;
        result["avg_latency_us"] = avg;
        result["p50_latency_us"] = p50;
        result["p95_latency_us"] = p95;
        result["p99_latency_us"] = p99;
        
        LOG_INFO("Benchmark complete: ", result["ops_per_sec"].get<double>(), " ops/sec");
        response.setJson(result.dump());
        
    } catch (const std::exception& e) {
        LOG_ERROR("Benchmark error: ", e.what());
        response.setError(400, e.what());
    } catch (...) {
        LOG_ERROR("Benchmark unknown error");
        response.setError(500, "Unknown benchmark error");
    }
    
    return response;
}

static HttpResponse handle_api_commands(const HttpRequest&) {
    HttpResponse response;
    
    auto commands = get_all_commands();
    nlohmann::json result = nlohmann::json::array();
    
    for (const auto& cmd : commands) {
        result.push_back(cmd);
    }
    
    response.setJson(result.dump());
    return response;
}

static void handle_http_client(int client_fd) {
    g_httpConnections++;
    g_httpRequests++;
    
    set_socket_timeout(client_fd, g_httpConfig.readTimeoutMs);
    
    HttpRequest req = parse_request(client_fd);
    HttpResponse response;
    
    if (req.method.empty()) {
        response.setError(400, "Bad Request");
    } else if (req.method == "OPTIONS") {
        // CORS preflight
        response.statusCode = 204;
        response.statusText = "No Content";
        response.body = "";
    } else if (req.path == "/api/exec" && req.method == "POST") {
        response = handle_api_exec(req);
    } else if (req.path == "/api/stats") {
        response = handle_api_stats(req);
    } else if (req.path == "/api/keys") {
        response = handle_api_keys(req);
    } else if (req.path == "/api/benchmark" && req.method == "POST") {
        response = handle_api_benchmark(req);
    } else if (req.path == "/api/commands") {
        response = handle_api_commands(req);
    } else if (req.method == "GET") {
        response = handle_static_file(req.path);
    } else {
        response.setError(404, "Not Found");
    }
    
    if (response.statusCode >= 400) {
        g_httpErrors++;
    }
    
    send_response(client_fd, response);
    CLOSE_SOCKET(client_fd);
    g_httpConnections--;
}

static void http_server_thread(int port) {
    int server_fd;
#ifdef _WIN32
    server_fd = static_cast<int>(socket(AF_INET, SOCK_STREAM, 0));
#else
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
#endif
    
    if (server_fd < 0) {
        LOG_ERROR("Failed to create HTTP socket");
        return;
    }
    
    int reuse = 1;
#ifdef _WIN32
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, 
               reinterpret_cast<const char*>(&reuse), sizeof(reuse));
#else
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
#endif
    
    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;
    
    if (bind(server_fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        LOG_ERROR("Failed to bind HTTP socket to port ", port);
        CLOSE_SOCKET(server_fd);
        return;
    }
    
    if (listen(server_fd, SOMAXCONN) < 0) {
        LOG_ERROR("Failed to listen on HTTP socket");
        CLOSE_SOCKET(server_fd);
        return;
    }
    
    g_httpServerFd = server_fd;
    g_httpRunning = true;
    
    LOG_INFO("HTTP API server listening on port: ", port);
    
    // Set non-blocking for shutdown checking
#ifdef _WIN32
    u_long mode = 1;
    ioctlsocket(server_fd, FIONBIO, &mode);
#else
    int flags = fcntl(server_fd, F_GETFL, 0);
    fcntl(server_fd, F_SETFL, flags | O_NONBLOCK);
#endif
    
    auto& threadPool = getBackgroundThreadPool();
    
    while (!g_shutdownFlag.load()) {
        struct sockaddr_in clientAddr;
        socklen_t clientLen = sizeof(clientAddr);
        
#ifdef _WIN32
        int client_fd = static_cast<int>(accept(server_fd, (struct sockaddr*)&clientAddr, &clientLen));
        if (client_fd == INVALID_SOCKET) {
            if (WSAGetLastError() == WSAEWOULDBLOCK) {
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
                continue;
            }
            continue;
        }
#else
        int client_fd = accept(server_fd, (struct sockaddr*)&clientAddr, &clientLen);
        if (client_fd < 0) {
            if (errno == EWOULDBLOCK || errno == EAGAIN) {
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
                continue;
            }
            continue;
        }
#endif
        
        // Check connection limit
        if (g_httpConnections.load() >= g_httpConfig.maxConnections) {
            HttpResponse response;
            response.setError(503, "Service Unavailable");
            send_response(client_fd, response);
            CLOSE_SOCKET(client_fd);
            continue;
        }
        
        threadPool.execute([client_fd]() {
            handle_http_client(client_fd);
        });
    }
    
    CLOSE_SOCKET(server_fd);
    g_httpRunning = false;
    LOG_INFO("HTTP server stopped");
}

void start_http_server_async(int port, const HttpServerConfig& config) {
    g_httpConfig = config;
    std::thread(http_server_thread, port).detach();
}

void stop_http_server() {
    if (g_httpServerFd >= 0) {
        CLOSE_SOCKET(g_httpServerFd);
        g_httpServerFd = -1;
    }
}

bool is_http_server_running() {
    return g_httpRunning.load();
}

HttpStats get_http_stats() {
    return {
        g_httpRequests.load(),
        g_httpConnections.load(),
        g_httpErrors.load()
    };
}

} // namespace raidriar
