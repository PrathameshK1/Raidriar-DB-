#include "logger.h"
#include <ctime>

namespace raidriar {

Logger& Logger::getInstance() {
    static Logger instance;
    return instance;
}

Logger::~Logger() {
    if (_fileStream && _fileStream->is_open()) {
        _fileStream->close();
    }
}

void Logger::setLogFile(const std::string& path) {
    std::lock_guard<std::mutex> lock(_mutex);
    _fileStream = std::make_unique<std::ofstream>(path, std::ios::app);
    if (!_fileStream->is_open()) {
        std::cerr << "Failed to open log file: " << path << std::endl;
        _fileStream.reset();
    }
}

std::string Logger::getTimestamp() const {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;
    
    std::tm tm_buf;
#ifdef _WIN32
    localtime_s(&tm_buf, &time);
#else
    localtime_r(&time, &tm_buf);
#endif
    
    std::ostringstream oss;
    oss << std::put_time(&tm_buf, "%Y-%m-%d %H:%M:%S");
    oss << '.' << std::setfill('0') << std::setw(3) << ms.count();
    return oss.str();
}

std::string Logger::getLevelString(LogLevel level) const {
    switch (level) {
        case LogLevel::DEBUG: return "DEBUG";
        case LogLevel::INFO:  return "INFO ";
        case LogLevel::WARN:  return "WARN ";
        case LogLevel::ERROR: return "ERROR";
        case LogLevel::FATAL: return "FATAL";
        default: return "UNKNOWN";
    }
}

std::string Logger::getLevelColor(LogLevel level) const {
    if (!_colorsEnabled) return "";
    switch (level) {
        case LogLevel::DEBUG: return "\033[36m";  // Cyan
        case LogLevel::INFO:  return "\033[32m";  // Green
        case LogLevel::WARN:  return "\033[33m";  // Yellow
        case LogLevel::ERROR: return "\033[31m";  // Red
        case LogLevel::FATAL: return "\033[35m";  // Magenta
        default: return "";
    }
}

std::string Logger::extractFilename(const char* path) const {
    std::string fullPath(path);
    size_t pos = fullPath.find_last_of("/\\");
    if (pos != std::string::npos) {
        return fullPath.substr(pos + 1);
    }
    return fullPath;
}

void Logger::writeLog(LogLevel level, const char* file, int line, const std::string& message) {
    std::lock_guard<std::mutex> lock(_mutex);
    
    std::string timestamp = getTimestamp();
    std::string levelStr = getLevelString(level);
    std::string filename = extractFilename(file);
    
    // Console output with colors
    if (_consoleEnabled) {
        std::string color = getLevelColor(level);
        std::string reset = _colorsEnabled ? "\033[0m" : "";
        
        std::cout << color << "[" << timestamp << "] "
                  << "[" << levelStr << "] "
                  << "[" << filename << ":" << line << "] "
                  << message << reset << std::endl;
    }
    
    // File output without colors
    if (_fileStream && _fileStream->is_open()) {
        *_fileStream << "[" << timestamp << "] "
                     << "[" << levelStr << "] "
                     << "[" << filename << ":" << line << "] "
                     << message << std::endl;
        _fileStream->flush();
    }
}

} // namespace raidriar

