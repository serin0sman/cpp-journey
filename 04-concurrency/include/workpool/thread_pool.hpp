#pragma once

#include <cstddef>
#include <future>
#include <stdexcept>
#include <thread>
#include <type_traits>
#include <utility>

// Contract level: this header declares the public API and its behavior contract.
// There are no stub definitions --- implementing every declared operation, and
// choosing the private state behind it, is your work. The tests in
// tests/test_thread_pool.cpp are the detailed spec.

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
    // Your private state goes here; the tests only use the public API above.
};

}  // namespace workpool
