#include <workpool/thread_pool.hpp>

#include <atomic>
#include <barrier>
#include <cstddef>
#include <future>
#include <memory>
#include <stdexcept>
#include <vector>

#include <catch2/catch_test_macros.hpp>

TEST_CASE("ThreadPool rejects zero workers", "[thread_pool]") {
    REQUIRE_THROWS_AS(workpool::ThreadPool(0), std::invalid_argument);
}

TEST_CASE("ThreadPool reports worker_count and returns task results", "[thread_pool]") {
    workpool::ThreadPool pool(4);
    REQUIRE(pool.worker_count() == 4);

    auto no_args = pool.submit([] { return 42; });
    REQUIRE(no_args.get() == 42);

    auto with_args = pool.submit([](int a, int b) { return a + b; }, 2, 3);
    REQUIRE(with_args.get() == 5);
}

TEST_CASE("ThreadPool supports move-only callables and arguments", "[thread_pool]") {
    workpool::ThreadPool pool(2);

    auto callable = pool.submit([p = std::make_unique<int>(7)] { return *p; });
    REQUIRE(callable.get() == 7);

    auto argument = pool.submit(
        [](std::unique_ptr<int> p) { return *p + 1; },
        std::make_unique<int>(9));
    REQUIRE(argument.get() == 10);
}

TEST_CASE("ThreadPool propagates task exceptions through futures", "[thread_pool]") {
    workpool::ThreadPool pool(2);

    auto throwing = pool.submit([]() -> int { throw std::runtime_error("boom"); });
    REQUIRE_THROWS_AS(throwing.get(), std::runtime_error);

    // The pool must still be usable afterwards.
    auto ok = pool.submit([] { return 1; });
    REQUIRE(ok.get() == 1);
}

TEST_CASE("ThreadPool completes many tasks", "[thread_pool]") {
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
    std::atomic<int> counter{0};
    workpool::ThreadPool pool(4);

    std::vector<std::future<void>> futures;
    futures.reserve(200);
    for (int i = 0; i < 200; ++i) {
        futures.push_back(pool.submit([&counter] { counter.fetch_add(1); }));
    }

    pool.shutdown();
    REQUIRE(counter.load() == 200);
    pool.shutdown();  // idempotent

    for (auto& f : futures) {
        f.get();
    }

    REQUIRE_THROWS_AS(pool.submit([] { return 1; }), std::runtime_error);
}

TEST_CASE("ThreadPool destructor drains queued work", "[thread_pool]") {
    std::atomic<int> counter{0};
    {
        workpool::ThreadPool pool(3);
        for (int i = 0; i < 200; ++i) {
            (void)pool.submit([&counter] { counter.fetch_add(1); });
        }
    }
    REQUIRE(counter.load() == 200);
}

TEST_CASE("ThreadPool runs tasks on multiple workers", "[thread_pool]") {
    workpool::ThreadPool pool(4);
    std::barrier<> sync_point{4};

    std::vector<std::future<void>> futures;
    futures.reserve(4);
    for (int i = 0; i < 4; ++i) {
        futures.push_back(pool.submit([&sync_point] { sync_point.arrive_and_wait(); }));
    }
    for (auto& f : futures) {
        f.get();
    }
}

