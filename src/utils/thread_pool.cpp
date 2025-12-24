#include "thread_pool.h"
#include "logger.h"

namespace raidriar {

ThreadPool::ThreadPool(size_t numThreads) {
    for (size_t i = 0; i < numThreads; ++i) {
        _threads.emplace_back(&ThreadPool::workerThread, this);
    }
    LOG_INFO("ThreadPool initialized with ", numThreads, " threads");
}

ThreadPool::~ThreadPool() {
    shutdown();
}

void ThreadPool::workerThread() {
    while (true) {
        std::function<void()> task;
        
        {
            std::unique_lock<std::mutex> lock(_mutex);
            _condition.wait(lock, [this] {
                return _stopped.load() || !_tasks.empty();
            });
            
            if (_stopped.load() && _tasks.empty()) {
                return;
            }
            
            task = std::move(_tasks.front());
            _tasks.pop();
        }
        
        _activeThreads++;
        try {
            task();
        } catch (const std::exception& e) {
            LOG_ERROR("Task exception: ", e.what());
        } catch (...) {
            LOG_ERROR("Task threw unknown exception");
        }
        _activeThreads--;
        _tasksCompleted++;
    }
}

void ThreadPool::execute(std::function<void()> task) {
    {
        std::unique_lock<std::mutex> lock(_mutex);
        if (_stopped) {
            LOG_WARN("Attempted to execute on stopped ThreadPool");
            return;
        }
        _tasks.emplace(std::move(task));
    }
    _condition.notify_one();
}

void ThreadPool::shutdown() {
    {
        std::unique_lock<std::mutex> lock(_mutex);
        if (_stopped.exchange(true)) {
            return; // Already stopped
        }
    }
    
    _condition.notify_all();
    
    for (auto& thread : _threads) {
        if (thread.joinable()) {
            thread.join();
        }
    }
    
    LOG_INFO("ThreadPool shut down. Tasks completed: ", _tasksCompleted.load());
}

size_t ThreadPool::getQueueSize() const {
    std::unique_lock<std::mutex> lock(_mutex);
    return _tasks.size();
}

// Global thread pools
static std::unique_ptr<ThreadPool> g_clientPool;
static std::unique_ptr<ThreadPool> g_backgroundPool;
static std::once_flag g_clientPoolFlag;
static std::once_flag g_backgroundPoolFlag;

ThreadPool& getClientThreadPool() {
    std::call_once(g_clientPoolFlag, []() {
        size_t numThreads = std::max(4u, std::thread::hardware_concurrency() * 2);
        g_clientPool = std::make_unique<ThreadPool>(numThreads);
    });
    return *g_clientPool;
}

ThreadPool& getBackgroundThreadPool() {
    std::call_once(g_backgroundPoolFlag, []() {
        g_backgroundPool = std::make_unique<ThreadPool>(2);
    });
    return *g_backgroundPool;
}

} // namespace raidriar

