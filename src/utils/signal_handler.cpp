#include "signal_handler.h"
#include "logger.h"
#include <csignal>
#include <thread>
#include <chrono>

#ifdef _WIN32
#include <windows.h>
#endif

namespace raidriar {

std::atomic<bool> g_shutdownFlag{false};

// Signal handler function (must be static/global for signal())
static void signalCallback(int signum) {
    const char* signalName = "UNKNOWN";
    switch (signum) {
        case SIGINT:  signalName = "SIGINT"; break;
        case SIGTERM: signalName = "SIGTERM"; break;
#ifndef _WIN32
        case SIGHUP:  signalName = "SIGHUP"; break;
#endif
    }
    
    // Use write() for async-signal-safety (cout is not safe)
    const char* msg = "\n[SIGNAL] Shutdown requested\n";
    #ifdef _WIN32
    _write(1, msg, strlen(msg));
    #else
    (void)write(1, msg, strlen(msg));
    #endif
    
    g_shutdownFlag.store(true);
    SignalHandler::getInstance().requestShutdown();
}

#ifdef _WIN32
static BOOL WINAPI consoleHandler(DWORD signal) {
    if (signal == CTRL_C_EVENT || signal == CTRL_BREAK_EVENT || signal == CTRL_CLOSE_EVENT) {
        signalCallback(SIGINT);
        return TRUE;
    }
    return FALSE;
}
#endif

SignalHandler& SignalHandler::getInstance() {
    static SignalHandler instance;
    return instance;
}

void SignalHandler::initialize() {
    LOG_INFO("Initializing signal handlers...");
    
#ifdef _WIN32
    SetConsoleCtrlHandler(consoleHandler, TRUE);
    signal(SIGINT, signalCallback);
    signal(SIGTERM, signalCallback);
#else
    struct sigaction sa;
    sa.sa_handler = signalCallback;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    
    sigaction(SIGINT, &sa, nullptr);
    sigaction(SIGTERM, &sa, nullptr);
    sigaction(SIGHUP, &sa, nullptr);
    
    // Ignore SIGPIPE (broken pipe)
    signal(SIGPIPE, SIG_IGN);
#endif
    
    LOG_INFO("Signal handlers initialized");
}

void SignalHandler::onShutdown(std::function<void()> callback) {
    std::lock_guard<std::mutex> lock(_mutex);
    _callbacks.push_back(std::move(callback));
}

void SignalHandler::requestShutdown() {
    if (_shutdownRequested.exchange(true)) {
        return; // Already shutting down
    }
    
    executeCallbacks();
}

void SignalHandler::executeCallbacks() {
    std::vector<std::function<void()>> callbacks;
    {
        std::lock_guard<std::mutex> lock(_mutex);
        callbacks = _callbacks;
    }
    
    for (auto& callback : callbacks) {
        try {
            callback();
        } catch (const std::exception& e) {
            LOG_ERROR("Shutdown callback error: ", e.what());
        }
    }
}

void SignalHandler::waitForShutdown() {
    while (!_shutdownRequested.load()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

} // namespace raidriar

