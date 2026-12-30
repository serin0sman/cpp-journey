#include <workpool/bounded_queue.hpp>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <future>
#include <memory>
#include <optional>
#include <thread>
#include <vector>

#include <catch2/catch_test_macros.hpp>

using namespace std::chrono_literals;
using workpool::BoundedQueue;

TEST_CASE("BoundedQueue rejects capacity 0", "[bounded_queue]") {
    REQUIRE_THROWS_AS(BoundedQueue<int>(0), std::invalid_argument);
}

TEST_CASE("BoundedQueue is FIFO and tracks size and capacity", "[bounded_queue]") {
    BoundedQueue<int> q(8);
    REQUIRE(q.capacity() == 8);
    REQUIRE(q.size() == 0);
    REQUIRE_FALSE(q.try_pop().has_value());

    REQUIRE(q.push(1));
    REQUIRE(q.push(2));
    REQUIRE(q.push(3));
    REQUIRE(q.size() == 3);

    auto first = q.pop();
    REQUIRE(first.has_value());
    REQUIRE(*first == 1);
    auto second = q.pop();
    REQUIRE(second.has_value());
    REQUIRE(*second == 2);
    auto third = q.pop();
    REQUIRE(third.has_value());
    REQUIRE(*third == 3);

    REQUIRE(q.size() == 0);
    REQUIRE_FALSE(q.try_pop().has_value());
}

TEST_CASE("BoundedQueue try_push honors capacity and try_pop removes", "[bounded_queue]") {
    BoundedQueue<int> q(2);
    REQUIRE(q.try_push(10));
    REQUIRE(q.try_push(20));
    REQUIRE_FALSE(q.try_push(30));
    REQUIRE(q.size() == 2);

    auto first = q.try_pop();
    REQUIRE(first.has_value());
    REQUIRE(*first == 10);
    REQUIRE(q.try_push(30));
    REQUIRE(q.size() == 2);

    auto second = q.try_pop();
    REQUIRE(second.has_value());
    REQUIRE(*second == 20);
    auto third = q.try_pop();
    REQUIRE(third.has_value());
    REQUIRE(*third == 30);
}

TEST_CASE("BoundedQueue close is idempotent, drains queued items, and rejects pushes",
          "[bounded_queue]") {
    BoundedQueue<int> q(4);
    REQUIRE(q.push(1));
    REQUIRE(q.push(2));
    q.close();
    q.close();
    REQUIRE(q.closed());
    REQUIRE_FALSE(q.push(3));
    REQUIRE_FALSE(q.try_push(4));

    auto first = q.pop();
    REQUIRE(first.has_value());
    REQUIRE(*first == 1);
    auto second = q.pop();
    REQUIRE(second.has_value());
    REQUIRE(*second == 2);

    REQUIRE_FALSE(q.pop().has_value());
    REQUIRE_FALSE(q.try_pop().has_value());
    REQUIRE(q.size() == 0);
}

TEST_CASE("BoundedQueue push blocks when full and resumes after a pop", "[bounded_queue]") {
    BoundedQueue<int> q(1);
    REQUIRE(q.push(1));

    auto blocked = std::async(std::launch::async, [&q] { return q.push(2); });
    REQUIRE(blocked.wait_for(150ms) == std::future_status::timeout);

    auto first = q.pop();
    REQUIRE(first.has_value());
    REQUIRE(*first == 1);

    REQUIRE(blocked.wait_for(2s) == std::future_status::ready);
    REQUIRE(blocked.get());

    auto second = q.try_pop();
    REQUIRE(second.has_value());
    REQUIRE(*second == 2);
}

TEST_CASE("BoundedQueue close wakes a blocked push", "[bounded_queue]") {
    BoundedQueue<int> q(1);
    REQUIRE(q.push(1));

    auto blocked = std::async(std::launch::async, [&q] { return q.push(2); });
    REQUIRE(blocked.wait_for(150ms) == std::future_status::timeout);

    q.close();
    REQUIRE(blocked.wait_for(2s) == std::future_status::ready);
    REQUIRE_FALSE(blocked.get());

    auto remaining = q.try_pop();
    REQUIRE(remaining.has_value());
    REQUIRE(*remaining == 1);
}

TEST_CASE("BoundedQueue pop blocks while empty and resumes after a push", "[bounded_queue]") {
    BoundedQueue<int> q(2);

    auto blocked = std::async(std::launch::async, [&q] { return q.pop(); });
    REQUIRE(blocked.wait_for(150ms) == std::future_status::timeout);

    REQUIRE(q.try_push(7));
    REQUIRE(blocked.wait_for(2s) == std::future_status::ready);

    auto value = blocked.get();
    REQUIRE(value.has_value());
    REQUIRE(*value == 7);
}

TEST_CASE("BoundedQueue close wakes a blocked pop", "[bounded_queue]") {
    BoundedQueue<int> q(2);

    auto blocked = std::async(std::launch::async, [&q] { return q.pop(); });
    REQUIRE(blocked.wait_for(150ms) == std::future_status::timeout);

    q.close();
    REQUIRE(blocked.wait_for(2s) == std::future_status::ready);
    REQUIRE_FALSE(blocked.get().has_value());
}

TEST_CASE("BoundedQueue supports move-only element types", "[bounded_queue]") {
    BoundedQueue<std::unique_ptr<int>> q(2);

    REQUIRE(q.push(std::make_unique<int>(5)));
    auto first = q.pop();
    REQUIRE(first.has_value());
    REQUIRE(**first == 5);

    auto owned = std::make_unique<int>(9);
    REQUIRE(q.try_push(std::move(owned)));
    REQUIRE(owned == nullptr);

    auto second = q.try_pop();
    REQUIRE(second.has_value());
    REQUIRE(**second == 9);
}

TEST_CASE("BoundedQueue survives multi-producer multi-consumer stress", "[bounded_queue][stress]") {
    constexpr int kProducers = 4;
    constexpr int kConsumers = 4;
    constexpr int kPerProducer = 5000;
    constexpr std::int64_t kBaseStep = 1'000'000;

    BoundedQueue<std::int64_t> q(64);
    std::atomic<std::int64_t> count{0};
    std::atomic<std::int64_t> sum{0};

    std::vector<std::thread> consumers;
    consumers.reserve(kConsumers);
    for (int c = 0; c < kConsumers; ++c) {
        consumers.emplace_back([&q, &count, &sum] {
            while (auto value = q.pop()) {
                count.fetch_add(1, std::memory_order_relaxed);
                sum.fetch_add(*value, std::memory_order_relaxed);
            }
        });
    }

    std::vector<std::thread> producers;
    producers.reserve(kProducers);
    for (int p = 0; p < kProducers; ++p) {
        producers.emplace_back([&q, p] {
            const std::int64_t base = static_cast<std::int64_t>(p) * kBaseStep;
            for (int i = 0; i < kPerProducer; ++i) {
                q.push(base + i);
            }
        });
    }

    for (auto& t : producers) {
        t.join();
    }
    q.close();
    for (auto& t : consumers) {
        t.join();
    }

    const std::int64_t expected_count =
        static_cast<std::int64_t>(kProducers) * kPerProducer;
    const std::int64_t expected_sum =
        kBaseStep * kPerProducer * 6 +  // sum of p = 0+1+2+3 = 6
        static_cast<std::int64_t>(kProducers) * (kPerProducer * (kPerProducer - 1) / 2);

    REQUIRE(count.load() == expected_count);
    REQUIRE(sum.load() == expected_sum);
}

