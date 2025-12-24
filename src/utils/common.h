#pragma once

// Platform detection and socket headers
#ifdef _WIN32
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #include <io.h>
    #pragma comment(lib, "ws2_32.lib")
    typedef int socklen_t;
    #define CLOSE_SOCKET closesocket
#else
    #include <sys/socket.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    #include <netinet/in.h>
    #include <fcntl.h>
    #include <errno.h>
    #define CLOSE_SOCKET close
#endif

#include <stdio.h>
#include <stdlib.h>
#include <iostream>
#include <cstring>
#include <sstream>
#include <cassert>
#include <vector>
#include <functional>
#include <chrono>
#include <algorithm>
#include <stdexcept>

namespace raidriar {

// Platform-specific socket initialization
bool init_sockets();
void cleanup_sockets();

// Utility functions
void die(const char* msg);
int recv_exactly(int fd, char* buf, size_t n_bytes);
int write_exactly(int fd, const char* buf, size_t n_bytes);
std::string to_lower(const std::string& str);

// Exception classes
class IncorrectProtocol : public std::runtime_error {
public:
    explicit IncorrectProtocol(const std::string& message) : std::runtime_error(message) {}
};

class SysCallFailure : public std::runtime_error {
public:
    explicit SysCallFailure(const std::string& message) : std::runtime_error(message) {}
};

class RedisServerError : public std::runtime_error {
public:
    explicit RedisServerError(const std::string& message) : std::runtime_error(message) {}
};

} // namespace raidriar
