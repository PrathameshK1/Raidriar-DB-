#pragma once

#include <vector>
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <atomic>
#include <future>
#include <memory>

namespace raidriar {

class ThreadPool {
public:
    explicit ThreadPool(size_t numThreads = std::thread::hardware_concurrency());
    ~ThreadPool();
    
    // Non-copyable
    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;
    
    // Submit a task to the pool
    template<typename F, typename... Args>
    auto submit(F&& f, Args&&... args) -> std::future<decltype(f(args...))> {
        using ReturnType = decltype(f(args...));
        
        auto task = std::make_shared<std::packaged_task<ReturnType()>>(
            std::bind(std::forward<F>(f), std::forward<Args>(args)...)
        );
        
        std::future<ReturnType> result = task->get_future();
        
        {
            std::unique_lock<std::mutex> lock(_mutex);
            if (_stopped) {
                throw std::runtime_error("Cannot submit to stopped ThreadPool");
            }
            _tasks.emplace([task]() { (*task)(); });
        }
        
        _condition.notify_one();
        return result;
    }
    
    // Submit a task without caring about the result
    void execute(std::function<void()> task);
    
    // Shutdown the pool
    void shutdown();
    
    // Get statistics
    size_t getActiveThreads() const { return _activeThreads.load(); }
    size_t getTotalThreads() const { return _threads.size(); }
    size_t getQueueSize() const;
    size_t getTasksCompleted() const { return _tasksCompleted.load(); }
    
    bool isRunning() const { return !_stopped.load(); }

private:
    void workerThread();
    
    std::vector<std::thread> _threads;
    std::queue<std::function<void()>> _tasks;
    
    mutable std::mutex _mutex;
    std::condition_variable _condition;
    
    std::atomic<bool> _stopped{false};
    std::atomic<size_t> _activeThreads{0};
    std::atomic<size_t> _tasksCompleted{0};
};

// Global thread pool for client connections
ThreadPool& getClientThreadPool();

// Global thread pool for background tasks
ThreadPool& getBackgroundThreadPool();

} // namespace raidriar

