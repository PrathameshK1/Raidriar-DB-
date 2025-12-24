#include <thread>
#include <iostream>
#include "utils/common.h"
#include "utils/config.h"
#include "core/store.h"
#include "server/http.h"
#include "commands/commands.h"
#include "protocol/parser.h"

using namespace raidriar;

// Forward declarations from server.cpp
namespace raidriar {
    void periodic_snapshot();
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
    
    // Initialize sockets (required on Windows)
    if (!init_sockets()) {
        std::cerr << "Failed to initialize sockets!" << std::endl;
        return 1;
    }
    
    // Parse command line arguments
    std::string config_path = "";
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--config" && i + 1 < argc) {
            config_path = argv[++i];
        } else if (arg == "--help" || arg == "-h") {
            std::cout << "Usage: raidriar [options]\n"
                      << "Options:\n"
                      << "  --config <path>  Path to config.json file\n"
                      << "  --help, -h       Show this help message\n";
            cleanup_sockets();
            return 0;
        }
    }
    
    // Read configuration
    if (!read_config(config_path)) {
        std::cout << "Unable to read config\n"
                  << "Please ensure config.json exists and is correctly setup\n"
                  << "Using default configuration...\n" << std::endl;
    }
    
    std::cout << "Configuration:" << std::endl;
    std::cout << "  RESP Port: " << GlobalConfig.port << std::endl;
    std::cout << "  HTTP Port: " << GlobalConfig.http_port << std::endl;
    std::cout << "  Snapshot Period: " << GlobalConfig.snapshot_period << " minutes" << std::endl;
    std::cout << std::endl;
    
    // Restore previous state if available
    if (!RedisStore::getInstance().restore()) {
        std::cout << "No previous state found. Starting with empty database..." << std::endl;
    } else {
        std::cout << "Previous state restored successfully!" << std::endl;
        auto stats = RedisStore::getInstance().getStats();
        std::cout << "  String keys: " << stats.string_keys << std::endl;
        std::cout << "  List keys: " << stats.list_keys << std::endl;
    }
    std::cout << std::endl;
    
    // Start periodic snapshot thread
    std::thread snapshot_thread(periodic_snapshot);
    snapshot_thread.detach();
    
    // Start HTTP API server
    start_http_server_async(GlobalConfig.http_port);
    
    // Setup and run RESP server
    int server_fd = setup_server();
    
    std::cout << "\nRaidriar is ready to accept connections." << std::endl;
    std::cout << "Use redis-cli -p " << GlobalConfig.port << " to connect." << std::endl;
    std::cout << "Web UI available at http://localhost:" << GlobalConfig.http_port << std::endl;
    std::cout << std::endl;
    
    handle_clients(server_fd);
    
    // Cleanup
    CLOSE_SOCKET(server_fd);
    cleanup_sockets();
    RedisStore::delInstance();
    return 0;
}
