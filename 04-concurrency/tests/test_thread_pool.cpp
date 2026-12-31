#include <workpool/thread_pool.hpp>

#include "test_support.hpp"

#include <atomic>
#include <chrono>
#include <cstddef>
#include <future>
#include <memory>
#include <stdexcept>
#include <thread>
#include <vector>

#include <catch2/catch_test_macros.hpp>

using test_support::kWakeLimit;
using test_support::Watchdog;
using namespace std::chrono_literals;

TEST_CASE("ThreadPool rejects zero workers", "[thread_pool]") {
    const Watchdog watchdog{"The constructor never returned."};
    REQUIRE_THROWS_AS(workpool::ThreadPool(0), std::invalid_argument);
}

TEST_CASE("ThreadPool reports worker_count and returns task results", "[thread_pool]") {
    const Watchdog watchdog{"A submitted task never ran. Are the workers started, and does submit() wake one?"};
    workpool::ThreadPool pool(4);
    REQUIRE(pool.worker_count() == 4);

    auto no_args = pool.submit([] { return 42; });
    REQUIRE(no_args.get() == 42);

    auto with_args = pool.submit([](int a, int b) { return a + b; }, 2, 3);
    REQUIRE(with_args.get() == 5);
}

TEST_CASE("ThreadPool supports move-only callables and arguments", "[thread_pool]") {
    const Watchdog watchdog{"A submitted task never ran. Are the workers started, and does submit() wake one?"};
    workpool::ThreadPool pool(2);

    auto callable = pool.submit([p = std::make_unique<int>(7)] { return *p; });
    REQUIRE(callable.get() == 7);

    auto argument = pool.submit(
        [](std::unique_ptr<int> p) { return *p + 1; },
        std::make_unique<int>(9));
    REQUIRE(argument.get() == 10);
}

TEST_CASE("ThreadPool propagates task exceptions through futures", "[thread_pool]") {
    const Watchdog watchdog{"A task never ran. Does a worker survive a task that throws?"};
    workpool::ThreadPool pool(2);

    auto throwing = pool.submit([]() -> int { throw std::runtime_error("boom"); });
    REQUIRE_THROWS_AS(throwing.get(), std::runtime_error);

    // The pool must still be usable afterwards.
    auto ok = pool.submit([] { return 1; });
    REQUIRE(ok.get() == 1);
}

TEST_CASE("ThreadPool completes many tasks", "[thread_pool]") {
    const Watchdog watchdog{"Some task never ran. Can a wake-up be missed between a worker finding no work and going to sleep?"};
    workpool::ThreadPool pool(8);
    constexpr int kN = 5000;

    std::vector<std::future<int>> futures;
    futures.reserve(kN);
    for (int i = 0; i < kN; ++i) {
        futures.push_back(pool.submit([i] { return i; }));
    }

    long long total = 0;
    for (auto& f : futures) {
        total += f.get();
    }
    REQUIRE(total == static_cast<long long>(kN) * (kN - 1) / 2);
}

TEST_CASE("ThreadPool shutdown drains queued work, is idempotent, and rejects new work",
          "[thread_pool]") {
    const Watchdog watchdog{
        "shutdown() or a future never returned. Is every idle worker woken when the pool stops?"};
    std::atomic<int> counter{0};
    workpool::ThreadPool pool(4);

    // Each task takes a moment, so most of them are still queued when shutdown() starts.
    std::vector<std::future<void>> futures;
    futures.reserve(200);
    for (int i = 0; i < 200; ++i) {
        futures.push_back(pool.submit([&counter] {
            std::this_thread::sleep_for(1ms);
            counter.fetch_add(1);
        }));
    }

    pool.shutdown();
    UNSCOPED_INFO("shutdown() must finish the queued tasks before it returns, not drop them");
    REQUIRE(counter.load() == 200);
    pool.shutdown();  // idempotent

    for (auto& f : futures) {
        f.get();
    }

    REQUIRE_THROWS_AS(pool.submit([] { return 1; }), std::runtime_error);
}

TEST_CASE("ThreadPool destructor drains queued work", "[thread_pool]") {
    const Watchdog watchdog{
        "The destructor never returned. Is every idle worker woken when the pool stops?"};
    std::atomic<int> counter{0};
    {
        workpool::ThreadPool pool(3);
        for (int i = 0; i < 200; ++i) {
            (void)pool.submit([&counter] {
                std::this_thread::sleep_for(1ms);
                counter.fetch_add(1);
            });
        }
    }
    UNSCOPED_INFO("the destructor must finish the queued tasks and join the workers");
    REQUIRE(counter.load() == 200);
}

TEST_CASE("ThreadPool runs tasks on multiple workers", "[thread_pool]") {
    const Watchdog watchdog{
        "submit() or a future never returned. submit() must not wait for the task to finish."};
    constexpr int kTasks = 4;
    // Declared before the pool, so that they outlive its workers.
    std::atomic<int> arrived{0};
    const auto deadline = std::chrono::steady_clock::now() + kWakeLimit;
    workpool::ThreadPool pool(kTasks);

    // Each task waits until all four are running at once, which takes four workers. A pool
    // that cannot do that gets `false` at the deadline instead of hanging.
    std::vector<std::future<bool>> futures;
    futures.reserve(kTasks);
    for (int i = 0; i < kTasks; ++i) {
        futures.push_back(pool.submit([&arrived, deadline] {
            arrived.fetch_add(1);
            while (arrived.load() < kTasks) {
                if (std::chrono::steady_clock::now() > deadline) return false;
                std::this_thread::yield();
            }
            return true;
        }));
    }
    for (auto& f : futures) {
        UNSCOPED_INFO("all four tasks must be able to run at the same time");
        REQUIRE(f.get());
    }
}
