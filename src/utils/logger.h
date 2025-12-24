#pragma once

// Undefine Windows macros that conflict with our enum
#ifdef ERROR
#undef ERROR
#endif

#include <iostream>
#include <sstream>
#include <string>
#include <chrono>
#include <iomanip>
#include <mutex>
#include <fstream>
#include <memory>

namespace raidriar {

enum class LogLevel {
    DEBUG = 0,
    INFO = 1,
    WARN = 2,
    ERR = 3,    // Renamed from ERROR to avoid Windows macro conflict
    FATAL = 4
};

class Logger {
public:
    static Logger& getInstance();
    
    void setLevel(LogLevel level) { _level = level; }
    LogLevel getLevel() const { return _level; }
    
    void setLogFile(const std::string& path);
    void enableConsole(bool enable) { _consoleEnabled = enable; }
    void enableColors(bool enable) { _colorsEnabled = enable; }
    
    template<typename... Args>
    void debug(const char* file, int line, Args&&... args) {
        log(LogLevel::DEBUG, file, line, std::forward<Args>(args)...);
    }
    
    template<typename... Args>
    void info(const char* file, int line, Args&&... args) {
        log(LogLevel::INFO, file, line, std::forward<Args>(args)...);
    }
    
    template<typename... Args>
    void warn(const char* file, int line, Args&&... args) {
        log(LogLevel::WARN, file, line, std::forward<Args>(args)...);
    }
    
    template<typename... Args>
    void error(const char* file, int line, Args&&... args) {
        log(LogLevel::ERR, file, line, std::forward<Args>(args)...);
    }
    
    template<typename... Args>
    void fatal(const char* file, int line, Args&&... args) {
        log(LogLevel::FATAL, file, line, std::forward<Args>(args)...);
    }

private:
    Logger() = default;
    ~Logger();
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;
    
    template<typename... Args>
    void log(LogLevel level, const char* file, int line, Args&&... args) {
        if (level < _level) return;
        
        std::ostringstream oss;
        (oss << ... << std::forward<Args>(args));
        
        writeLog(level, file, line, oss.str());
    }
    
    void writeLog(LogLevel level, const char* file, int line, const std::string& message);
    std::string getTimestamp() const;
    std::string getLevelString(LogLevel level) const;
    std::string getLevelColor(LogLevel level) const;
    std::string extractFilename(const char* path) const;
    
    LogLevel _level = LogLevel::INFO;
    bool _consoleEnabled = true;
    bool _colorsEnabled = true;
    std::mutex _mutex;
    std::unique_ptr<std::ofstream> _fileStream;
};

// Convenience macros
#define LOG_DEBUG(...) raidriar::Logger::getInstance().debug(__FILE__, __LINE__, __VA_ARGS__)
#define LOG_INFO(...)  raidriar::Logger::getInstance().info(__FILE__, __LINE__, __VA_ARGS__)
#define LOG_WARN(...)  raidriar::Logger::getInstance().warn(__FILE__, __LINE__, __VA_ARGS__)
#define LOG_ERROR(...) raidriar::Logger::getInstance().error(__FILE__, __LINE__, __VA_ARGS__)
#define LOG_FATAL(...) raidriar::Logger::getInstance().fatal(__FILE__, __LINE__, __VA_ARGS__)

} // namespace raidriar
