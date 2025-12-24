#include <thread>
#include <vector>
#include "../utils/common.h"
#include "../utils/config.h"
#include "../protocol/parser.h"
#include "../commands/commands.h"
#include "../core/store.h"

namespace raidriar {

void periodic_snapshot() {
    while (true) {
        redis_save({"save"});
        std::this_thread::sleep_for(
            std::chrono::minutes(GlobalConfig.snapshot_period));
    }
}

void process_request(const std::vector<std::string>& req, int client_fd) {
    if (req.size() == 0) {
        return;
    }

    if (req[0] == "COMMAND" || req[0] == "command") {
        // Required for redis-cli handshake
        const char* response = "*1\r\n$4\r\nPING\r\n";
        write_exactly(client_fd, response, strlen(response));
    } else {
        redis_func_type redis_func = get_redis_func(req[0]);
        std::unique_ptr<RObject> output = redis_func(req);
        if (output == nullptr) {
            throw RedisServerError("Redis cmd failed to return a valid RObject!");
        }
        std::string response = output->serialize();
        write_exactly(client_fd, response.c_str(), response.size());
    }
}

void handle_client(int client_fd) {
    RESPParser parser(client_fd);
    
    while (true) {
        try {
            std::vector<std::string> req = parser.read_new_request();
            if (req.size() == 0) {
                throw RedisServerError("Read empty request!");
            }
            req[0] = to_lower(req[0]);
            process_request(req, client_fd);
        } catch (std::runtime_error&) {
            break;
        }
    }
    
    CLOSE_SOCKET(client_fd);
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

    std::cout << "RESP server listening on port: " << GlobalConfig.port << std::endl;
    return server_fd;
}

void handle_clients(int server_fd) {
    std::vector<std::thread> client_threads;

    while (true) {
        struct sockaddr_in clientAddr;
        socklen_t clientAddrLen = sizeof(clientAddr);
        int client_fd;
        
#ifdef _WIN32
        client_fd = static_cast<int>(accept(server_fd, (struct sockaddr*)&clientAddr, &clientAddrLen));
#else
        client_fd = accept(server_fd, (struct sockaddr*)&clientAddr, &clientAddrLen);
#endif
        if (client_fd < 0) {
            die("accept");
        }
        
        client_threads.emplace_back(handle_client, client_fd);
    }
    
    for (auto& thread : client_threads) {
        thread.join();
    }
}

} // namespace raidriar
