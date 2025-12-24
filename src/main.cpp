#include <thread>
#include <iostream>
#include "utils/common.h"
#include "utils/config.h"
#include "utils/logger.h"
#include "utils/thread_pool.h"
#include "utils/signal_handler.h"
#include "core/store.h"
#include "server/http.h"
#include "commands/commands.h"
#include "protocol/parser.h"

using namespace raidriar;

// Forward declarations from server.cpp
namespace raidriar {
    void periodic_snapshot();
    void periodic_expiry_eviction();
    int setup_server();
    void handle_clients(int server_fd);
}

void print_banner() {
    std::cout << R"(
  ██████╗  █████╗ ██╗██████╗ ██████╗ ██╗ █████╗ ██████╗ 
  ██╔══██╗██╔══██╗██║██╔══██╗██╔══██╗██║██╔══██╗██╔══██╗
  ██████╔╝███████║██║██║  ██║██████╔╝██║███████║██████╔╝
  ██╔══██╗██╔══██║██║██║  ██║██╔══██╗██║██╔══██║██╔══██╗
  ██║  ██║██║  ██║██║██████╔╝██║  ██║██║██║  ██║██║  ██║
  ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝╚═════╝ ╚═╝  ╚═╝╚═╝╚═╝  ╚═╝╚═╝  ╚═╝
                                                v1.0.0
)" << std::endl;
}

int main(int argc, char* argv[]) {
    print_banner();
    
    // Initialize signal handlers for graceful shutdown
    SignalHandler::getInstance().initialize();
    
    // Initialize sockets (required on Windows)
    if (!init_sockets()) {
        std::cerr << "Failed to initialize sockets!" << std::endl;
        return 1;
    }
    
    // Parse command line arguments
    std::string config_path = "";
    bool verbose = false;
    
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--config" && i + 1 < argc) {
            config_path = argv[++i];
        } else if (arg == "--verbose" || arg == "-v") {
            verbose = true;
        } else if (arg == "--help" || arg == "-h") {
            std::cout << "Usage: raidriar [options]\n"
                      << "Options:\n"
                      << "  --config <path>  Path to config.json file\n"
                      << "  --verbose, -v    Enable verbose logging\n"
                      << "  --help, -h       Show this help message\n";
            cleanup_sockets();
            return 0;
        }
    }
    
    // Configure logging
    if (verbose) {
        Logger::getInstance().setLevel(LogLevel::DEBUG);
    }
    
    // Read configuration
    if (!read_config(config_path)) {
        LOG_WARN("Unable to read config, using defaults...");
    }
    
    LOG_INFO("Configuration:");
    LOG_INFO("  RESP Port: ", GlobalConfig.port);
    LOG_INFO("  HTTP Port: ", GlobalConfig.http_port);
    LOG_INFO("  Snapshot Period: ", GlobalConfig.snapshot_period, " minutes");
    
    // Restore previous state if available
    if (!Store::getInstance().restore()) {
        LOG_INFO("No previous state found. Starting with empty database...");
    } else {
        auto stats = Store::getInstance().getStats();
        LOG_INFO("Previous state restored successfully!");
        LOG_INFO("  String keys: ", stats.stringKeys);
        LOG_INFO("  List keys: ", stats.listKeys);
        LOG_INFO("  Hash keys: ", stats.hashKeys);
        LOG_INFO("  Set keys: ", stats.setKeys);
    }
    
    // Setup server socket first
    int server_fd = setup_server();
    
    // Start background threads
    std::thread snapshot_thread(periodic_snapshot);
    std::thread expiry_thread(periodic_expiry_eviction);
    
    // Start HTTP API server
    start_http_server_async(GlobalConfig.http_port);
    
    LOG_INFO("Raidriar is ready to accept connections.");
    LOG_INFO("Use redis-cli -p ", GlobalConfig.port, " to connect.");
    LOG_INFO("Web UI available at http://localhost:", GlobalConfig.http_port);
    
    // Register shutdown callbacks
    SignalHandler::getInstance().onShutdown([&]() {
        LOG_INFO("Shutting down gracefully...");
        
        // Save database before exit
        LOG_INFO("Saving database...");
        Store::getInstance().dump();
        
        // Shutdown thread pools
        getClientThreadPool().shutdown();
        getBackgroundThreadPool().shutdown();
    });
    
    // Handle clients (main loop)
    handle_clients(server_fd);
    
    // Wait for background threads
    if (snapshot_thread.joinable()) {
        snapshot_thread.join();
    }
    if (expiry_thread.joinable()) {
        expiry_thread.join();
    }
    
    // Cleanup
    CLOSE_SOCKET(server_fd);
    cleanup_sockets();
    
    LOG_INFO("Raidriar shutdown complete.");
    return 0;
}
