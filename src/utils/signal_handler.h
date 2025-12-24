#pragma once

#include <atomic>
#include <functional>
#include <mutex>
#include <vector>

namespace raidriar {

class SignalHandler {
public:
    static SignalHandler& getInstance();
    
    // Register shutdown callback
    void onShutdown(std::function<void()> callback);
    
    // Check if shutdown was requested
    bool isShutdownRequested() const { return _shutdownRequested.load(); }
    
    // Request shutdown (can be called from signal handler)
    void requestShutdown();
    
    // Initialize signal handlers
    void initialize();
    
    // Wait for shutdown signal
    void waitForShutdown();

private:
    SignalHandler() = default;
    ~SignalHandler() = default;
    SignalHandler(const SignalHandler&) = delete;
    SignalHandler& operator=(const SignalHandler&) = delete;
    
    void executeCallbacks();
    
    std::atomic<bool> _shutdownRequested{false};
    std::vector<std::function<void()>> _callbacks;
    std::mutex _mutex;
};

// Global shutdown flag for quick checks
extern std::atomic<bool> g_shutdownFlag;

} // namespace raidriar
