#include <workpool/bounded_queue.hpp>

#include "test_support.hpp"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <list>
#include <memory>
#include <optional>
#include <thread>
#include <vector>

#include <catch2/catch_test_macros.hpp>

using test_support::BackgroundCall;
using test_support::kStillBlocked;
using test_support::kWakeLimit;
using test_support::Watchdog;
using workpool::BoundedQueue;

TEST_CASE("BoundedQueue rejects capacity 0", "[bounded_queue]") {
    const Watchdog watchdog{"The constructor never returned."};
    REQUIRE_THROWS_AS(BoundedQueue<int>(0), std::invalid_argument);
}

TEST_CASE("BoundedQueue is FIFO and tracks size and capacity", "[bounded_queue]") {
    const Watchdog watchdog{"push() or pop() blocked although the queue had room or held items."};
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
    const Watchdog watchdog{"try_push() and try_pop() must never block."};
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
    const Watchdog watchdog{"After close(), neither push() nor pop() may block."};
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
    const Watchdog watchdog{"A push() or pop() never returned."};
    const auto q = std::make_shared<BoundedQueue<int>>(1);
    REQUIRE(q->push(1));

    BackgroundCall<bool> blocked{[q] { return q->push(2); }};
    UNSCOPED_INFO("push() on a full queue must wait for room");
    REQUIRE_FALSE(blocked.finished_within(kStillBlocked));

    auto first = q->pop();
    REQUIRE(first.has_value());
    REQUIRE(*first == 1);

    UNSCOPED_INFO("pop() made room, so the waiting push() must be woken");
    REQUIRE(blocked.finished_within(kWakeLimit));
    REQUIRE(blocked.get());

    auto second = q->try_pop();
    REQUIRE(second.has_value());
    REQUIRE(*second == 2);
}

TEST_CASE("BoundedQueue close wakes a blocked push", "[bounded_queue]") {
    const Watchdog watchdog{"close() or a push() never returned."};
    const auto q = std::make_shared<BoundedQueue<int>>(1);
    REQUIRE(q->push(1));

    std::list<BackgroundCall<bool>> blocked;
    for (int value = 2; value <= 4; ++value) {
        blocked.emplace_back([q, value] { return q->push(value); });
    }
    for (auto& call : blocked) {
        UNSCOPED_INFO("push() on a full queue must wait for room");
        REQUIRE_FALSE(call.finished_within(kStillBlocked));
    }

    q->close();
    for (auto& call : blocked) {
        UNSCOPED_INFO("close() must wake every waiting push(), not just one");
        REQUIRE(call.finished_within(kWakeLimit));
        UNSCOPED_INFO("a push() woken by close() must return false");
        REQUIRE_FALSE(call.get());
    }

    auto remaining = q->try_pop();
    REQUIRE(remaining.has_value());
    REQUIRE(*remaining == 1);
    REQUIRE_FALSE(q->try_pop().has_value());
}

TEST_CASE("BoundedQueue pop blocks while empty and resumes after a push", "[bounded_queue]") {
    const Watchdog watchdog{"A try_push() or pop() never returned."};
    const auto q = std::make_shared<BoundedQueue<int>>(2);

    BackgroundCall<std::optional<int>> blocked{[q] { return q->pop(); }};
    UNSCOPED_INFO("pop() on an empty, open queue must wait for a value");
    REQUIRE_FALSE(blocked.finished_within(kStillBlocked));

    REQUIRE(q->try_push(7));
    UNSCOPED_INFO("a value arrived, so the waiting pop() must be woken");
    REQUIRE(blocked.finished_within(kWakeLimit));

    auto value = blocked.get();
    REQUIRE(value.has_value());
    REQUIRE(*value == 7);
}

TEST_CASE("BoundedQueue close wakes a blocked pop", "[bounded_queue]") {
    const Watchdog watchdog{"close() or a pop() never returned."};
    const auto q = std::make_shared<BoundedQueue<int>>(2);

    std::list<BackgroundCall<std::optional<int>>> blocked;
    for (int i = 0; i < 3; ++i) {
        blocked.emplace_back([q] { return q->pop(); });
    }
    for (auto& call : blocked) {
        UNSCOPED_INFO("pop() on an empty, open queue must wait for a value");
        REQUIRE_FALSE(call.finished_within(kStillBlocked));
    }

    q->close();
    for (auto& call : blocked) {
        UNSCOPED_INFO("close() must wake every waiting pop(), not just one");
        REQUIRE(call.finished_within(kWakeLimit));
        UNSCOPED_INFO("a pop() woken by close() on an empty queue must return nullopt");
        REQUIRE_FALSE(call.get().has_value());
    }
}

TEST_CASE("BoundedQueue supports move-only element types", "[bounded_queue]") {
    const Watchdog watchdog{"push() or pop() blocked although the queue had room or held items."};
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
    const Watchdog watchdog{
        "A producer or consumer was never woken. For each wait: what is it waiting for, and "
        "which operations must wake it?",
        std::chrono::seconds{30}};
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

