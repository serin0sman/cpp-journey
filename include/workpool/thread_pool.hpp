#pragma once

#include <cstddef>
#include <future>
#include <stdexcept>
#include <thread>
#include <type_traits>
#include <utility>

namespace workpool {

/// A fixed-size pool of worker threads executing submitted tasks.
///
/// The tests in tests/test_thread_pool.cpp are the detailed spec.
/// Behavior contract:
///  - workers must be >= 1; constructing with 0 throws std::invalid_argument.
///  - worker_count() returns the number of workers the pool was constructed with.
///  - submit(f, args...) schedules f(args...) on a worker and returns a
///    std::future for its result. Task exceptions are captured and rethrown by
///    future::get(). Move-only callables and move-only arguments must work.
///  - shutdown() blocks until every task submitted before the call has finished
///    (queued tasks are drained, not dropped). It is idempotent. After
///    shutdown() returns, submit() throws std::runtime_error.
///  - The destructor performs shutdown(): it drains queued work and joins all
///    workers before returning, and must not throw.
///  - Tasks run on worker threads (the barrier test checks real parallelism).
class ThreadPool {
public:
    explicit ThreadPool(std::size_t workers = std::thread::hardware_concurrency());
    ~ThreadPool();

    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;

    template <class F, class... Args>
    std::future<std::invoke_result_t<F, Args...>> submit(F&& f, Args&&... args);

    void shutdown();
    std::size_t worker_count() const;

private:
    // TODO: add worker threads, the task queue, shutdown state and sync here.
    // You decide how tasks are represented so move-only callables work
    // (for example std::move_only_function with C++23, or a wrapper around
    // std::packaged_task). Write the choice in docs/decisions.md.
};

// ============================ implement below ============================
// Replace each stub with a real implementation. The stubs throw so the test
// suite fails until you start.
//
// Things to get right:
//  - submit() must not block waiting for the task to run; it returns a future.
//  - shutdown() must stop new submissions, drain queued tasks, then join.
//  - The destructor must not destroy members a worker is still using, and
//    must never let an exception escape.
//  - A task that throws must not kill the worker or the pool.
//  - submit() after shutdown() throws std::runtime_error.

inline ThreadPool::ThreadPool(std::size_t workers) {
    (void)workers;
    throw std::logic_error("TODO: implement ThreadPool::ThreadPool");
}

inline ThreadPool::~ThreadPool() {
    // TODO: graceful shutdown: stop accepting, drain queued tasks, join workers.
}

template <class F, class... Args>
std::future<std::invoke_result_t<F, Args...>> ThreadPool::submit(F&& f, Args&&... args) {
    (void)f;
    ((void)args, ...);
    throw std::logic_error("TODO: implement ThreadPool::submit");
}

inline void ThreadPool::shutdown() {
    throw std::logic_error("TODO: implement ThreadPool::shutdown");
}

inline std::size_t ThreadPool::worker_count() const {
    throw std::logic_error("TODO: implement ThreadPool::worker_count");
}

}  // namespace workpool

