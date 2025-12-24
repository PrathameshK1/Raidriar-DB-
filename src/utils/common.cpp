#include "common.h"

namespace raidriar {

bool init_sockets() {
#ifdef _WIN32
    WSADATA wsaData;
    int result = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (result != 0) {
        std::cerr << "WSAStartup failed: " << result << std::endl;
        return false;
    }
    return true;
#else
    return true; // No init needed on Unix
#endif
}

void cleanup_sockets() {
#ifdef _WIN32
    WSACleanup();
#endif
}

void die(const char* msg) {
#ifdef _WIN32
    std::cerr << msg << ": error code " << WSAGetLastError() << std::endl;
#else
    perror(msg);
#endif
    exit(EXIT_FAILURE);
}

std::string to_lower(const std::string& str) {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(), 
                   [](unsigned char c){ return std::tolower(c); });
    return result;
}

int recv_exactly(int fd, char* buf, size_t n_bytes) {
    while (n_bytes > 0) {
#ifdef _WIN32
        int bytesRead = recv(fd, buf, static_cast<int>(n_bytes), 0);
#else
        ssize_t bytesRead = recv(fd, buf, n_bytes, 0);
#endif
        if (bytesRead <= 0) {
#ifdef _WIN32
            std::cerr << "recv error: " << WSAGetLastError() << std::endl;
#else
            perror("recv");
#endif
            return -1;
        }
        assert(static_cast<size_t>(bytesRead) <= n_bytes);
        n_bytes -= static_cast<size_t>(bytesRead);
        buf += bytesRead;
    }
    return 0;
}

int write_exactly(int fd, const char* buf, size_t n_bytes) {
    while (n_bytes > 0) {
#ifdef _WIN32
        int bytesSent = send(fd, buf, static_cast<int>(n_bytes), 0);
#else
        ssize_t bytesSent = send(fd, buf, n_bytes, 0);
#endif
        if (bytesSent <= 0) {
#ifdef _WIN32
            std::cerr << "send error: " << WSAGetLastError() << std::endl;
#else
            perror("send");
#endif
            return -1;
        }
        assert(static_cast<size_t>(bytesSent) <= n_bytes);
        n_bytes -= static_cast<size_t>(bytesSent);
        buf += bytesSent;
    }
    return 0;
}

} // namespace raidriar
