#include <thread>
#include <vector>
#include <atomic>
#include "../utils/common.h"
#include "../utils/config.h"
#include "../utils/logger.h"
#include "../utils/thread_pool.h"
#include "../utils/signal_handler.h"
#include "../protocol/parser.h"
#include "../commands/commands.h"
#include "../core/store.h"

namespace raidriar {

// Connection statistics
static std::atomic<size_t> g_totalConnections{0};
static std::atomic<size_t> g_activeConnections{0};

void periodic_snapshot() {
    while (!g_shutdownFlag.load()) {
        // Sleep in small increments to check shutdown flag
        for (int i = 0; i < GlobalConfig.snapshot_period * 60 && !g_shutdownFlag.load(); ++i) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
        
        if (!g_shutdownFlag.load()) {
            LOG_INFO("Running periodic snapshot...");
            Store::getInstance().dump();
        }
    }
    LOG_DEBUG("Snapshot thread exiting");
}

void periodic_expiry_eviction() {
    while (!g_shutdownFlag.load()) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        
        if (!g_shutdownFlag.load()) {
            Store::getInstance().runExpiryEviction();
        }
    }
    LOG_DEBUG("Expiry eviction thread exiting");
}

void process_request(const std::vector<std::string>& req, int client_fd) {
    if (req.empty()) {
        return;
    }

    std::string cmd = to_lower(req[0]);
    
    if (cmd == "command" || cmd == "docs") {
        // Required for redis-cli handshake
        const char* response = "*1\r\n$4\r\nPING\r\n";
        write_exactly(client_fd, response, strlen(response));
        return;
    }
    
    auto redis_func = get_redis_func(cmd);
    
    if (!redis_func) {
        auto error = std::make_unique<Error>("ERR unknown command '" + cmd + "'");
        std::string response = error->serialize();
        write_exactly(client_fd, response.c_str(), response.size());
        return;
    }
    
    try {
        auto output = redis_func(req);
        if (output) {
            std::string response = output->serialize();
            write_exactly(client_fd, response.c_str(), response.size());
        }
    } catch (const std::exception& e) {
        LOG_ERROR("Command execution error: ", e.what());
        auto error = std::make_unique<Error>(std::string("ERR ") + e.what());
        std::string response = error->serialize();
        write_exactly(client_fd, response.c_str(), response.size());
    }
}

void handle_client(int client_fd) {
    g_activeConnections++;
    g_totalConnections++;
    
    LOG_DEBUG("Client connected (fd=", client_fd, ", active=", g_activeConnections.load(), ")");
    
    RESPParser parser(client_fd);
    
    while (!g_shutdownFlag.load()) {
        try {
            std::vector<std::string> req = parser.read_new_request();
            if (req.empty()) {
                break;
            }
            process_request(req, client_fd);
        } catch (const std::exception& e) {
            LOG_DEBUG("Client disconnected: ", e.what());
            break;
        }
    }
    
    CLOSE_SOCKET(client_fd);
    g_activeConnections--;
    LOG_DEBUG("Client disconnected (fd=", client_fd, ", active=", g_activeConnections.load(), ")");
}

int setup_server() {
    int server_fd;
#ifdef _WIN32
    server_fd = static_cast<int>(socket(AF_INET, SOCK_STREAM, 0));
#else
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
#endif
    if (server_fd == -1) {
        die("socket");
    }
    
    int reuse = 1;
#ifdef _WIN32
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, 
                   reinterpret_cast<const char*>(&reuse), sizeof(reuse)) == -1) {
#else
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) == -1) {
#endif
        die("setsockopt");
    }
    
    struct sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(GlobalConfig.port);
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    
    if (bind(server_fd, (const sockaddr*)&serverAddr, sizeof(serverAddr)) == -1) {
        die("bind");
    }
    
    if (listen(server_fd, SOMAXCONN) == -1) {
        die("listen");
    }

    LOG_INFO("RESP server listening on port: ", GlobalConfig.port);
    return server_fd;
}

void handle_clients(int server_fd) {
    auto& threadPool = getClientThreadPool();
    
    // Set socket to non-blocking for shutdown checking
#ifdef _WIN32
    u_long mode = 1;
    ioctlsocket(server_fd, FIONBIO, &mode);
#else
    int flags = fcntl(server_fd, F_GETFL, 0);
    fcntl(server_fd, F_SETFL, flags | O_NONBLOCK);
#endif
    
    while (!g_shutdownFlag.load()) {
        struct sockaddr_in clientAddr;
        socklen_t clientAddrLen = sizeof(clientAddr);
        int client_fd;
        
#ifdef _WIN32
        client_fd = static_cast<int>(accept(server_fd, (struct sockaddr*)&clientAddr, &clientAddrLen));
        if (client_fd == INVALID_SOCKET) {
            if (WSAGetLastError() == WSAEWOULDBLOCK) {
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
                continue;
            }
            if (g_shutdownFlag.load()) break;
            continue;
        }
#else
        client_fd = accept(server_fd, (struct sockaddr*)&clientAddr, &clientAddrLen);
        if (client_fd < 0) {
            if (errno == EWOULDBLOCK || errno == EAGAIN) {
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
                continue;
            }
            if (g_shutdownFlag.load()) break;
            continue;
        }
#endif
        
        // Submit client to thread pool instead of creating new thread
        threadPool.execute([client_fd]() {
            handle_client(client_fd);
        });
    }
    
    LOG_INFO("Server stopping, waiting for client connections to close...");
    
    // Wait for active connections to finish
    int waitCount = 0;
    while (g_activeConnections.load() > 0 && waitCount < 50) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        waitCount++;
    }
    
    if (g_activeConnections.load() > 0) {
        LOG_WARN("Forcing shutdown with ", g_activeConnections.load(), " active connections");
    }
}

size_t getActiveConnections() {
    return g_activeConnections.load();
}

size_t getTotalConnections() {
    return g_totalConnections.load();
}

} // namespace raidriar
