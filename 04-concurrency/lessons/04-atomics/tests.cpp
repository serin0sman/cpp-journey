#include "exercises.hpp"
#include "test_support.hpp"

#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include <catch2/catch_test_macros.hpp>

// Catch2 assertions are not thread-safe: threads only record, the test thread checks.

TEST_CASE("Meter tracks count, sum and peak") {
    Meter meter;
    CHECK(meter.count() == 0);
    CHECK(meter.sum() == 0);
    CHECK(meter.peak() == 0);
    meter.record(5);
    meter.record(12);
    meter.record(3);
    CHECK(meter.count() == 3);
    CHECK(meter.sum() == 20);
    CHECK(meter.peak() == 12);
}

TEST_CASE("Meter loses nothing with many writers") {
    Meter meter;
    meter.record(0);
    std::atomic<int> errors{0};
    {
        std::vector<std::jthread> threads;
        for (std::uint64_t t = 0; t < 8; ++t) {
            threads.emplace_back([&, t] {
                try {
                    for (std::uint64_t i = 1; i <= 5000; ++i) meter.record(i * 8 + t);
                } catch (...) {
                    ++errors;
                }
            });
        }
    }
    CHECK(errors.load() == 0);
    CHECK(meter.count() == 40'001);
    // sum over i = 1..5000 and t = 0..7 of (8i + t)
    CHECK(meter.sum() == 64ULL * (5000ULL * 5001ULL / 2) + 28ULL * 5000ULL);
    CHECK(meter.peak() == 40'007);
}

TEST_CASE("Turnstile admits up to its limit and counts the rest") {
    Turnstile gate(2);
    CHECK(gate.try_enter());
    CHECK(gate.try_enter());
    CHECK_FALSE(gate.try_enter());
    CHECK_FALSE(gate.try_enter());
    CHECK(gate.admitted() == 2);
    CHECK(gate.refused() == 2);

    Turnstile closed(0);
    CHECK_FALSE(closed.try_enter());
    CHECK(closed.admitted() == 0);
    CHECK(closed.refused() == 1);
}

TEST_CASE("Turnstile never over-admits under contention") {
    for (int round = 0; round < 20; ++round) {
        Turnstile gate(1000);
        std::atomic<int> entered{0};
        {
            std::vector<std::jthread> threads;
            for (int t = 0; t < 8; ++t) {
                threads.emplace_back([&] {
                    try {
                        for (int i = 0; i < 300; ++i) {
                            if (gate.try_enter()) ++entered;
                        }
                    } catch (...) {
                    }
                });
            }
        }
        REQUIRE(entered.load() == 1000);
        REQUIRE(gate.admitted() == 1000);
        REQUIRE(gate.refused() == 1400);
    }
}

namespace {
struct Recipe {
    std::string name;
    std::vector<int> grams;
};
}  // namespace

TEST_CASE("Published is empty until something is published") {
    Published<std::string> box;
    CHECK(box.get() == nullptr);
    box.publish("hello");
    REQUIRE(box.get() != nullptr);
    CHECK(*box.get() == "hello");
    CHECK(box.get() == box.get());
}

TEST_CASE("Published hands a complete value to another thread") {
    for (int round = 0; round < 50; ++round) {
        Published<Recipe> box;
        REQUIRE(box.get() == nullptr);
        std::size_t seen_name = 0;
        int seen_total = 0;
        {
            const std::jthread reader([&] {
                try {
                    const Recipe* recipe = nullptr;
                    eventually([&] { return (recipe = box.get()) != nullptr; });
                    if (recipe == nullptr) return;
                    seen_name = recipe->name.size();
                    for (const int g : recipe->grams) seen_total += g;
                } catch (...) {
                }
            });
            box.publish(Recipe{"bread", {500, 350, 10, 7}});
        }
        REQUIRE(seen_name == 5);
        REQUIRE(seen_total == 867);
    }
}

TEST_CASE("SpinLock can be taken once and released") {
    SpinLock lock;
    REQUIRE(lock.try_lock());
    CHECK_FALSE(lock.try_lock());
    lock.unlock();
    CHECK(lock.try_lock());
    lock.unlock();
    REQUIRE_NOTHROW(lock.lock());
    CHECK_FALSE(lock.try_lock());
    lock.unlock();
}

TEST_CASE("SpinLock protects ordinary data") {
    SpinLock lock;
    REQUIRE(lock.try_lock());
    lock.unlock();
    long long total = 0;
    std::vector<int> history;
    {
        std::vector<std::jthread> threads;
        for (int t = 0; t < 4; ++t) {
            threads.emplace_back([&] {
                try {
                    for (int i = 0; i < 3000; ++i) {
                        const std::lock_guard guard{lock};
                        ++total;
                        history.push_back(i);
                    }
                } catch (...) {
                }
            });
        }
    }
    CHECK(total == 12'000);
    CHECK(history.size() == 12'000);
}

TEST_CASE("Baton starts with side 0 and alternates") {
    Baton baton;
    REQUIRE_NOTHROW(baton.wait_for(0));
    baton.pass();
    REQUIRE_NOTHROW(baton.wait_for(1));
    baton.pass();
    REQUIRE_NOTHROW(baton.wait_for(0));
}

TEST_CASE("Baton hands plain data back and forth between two threads") {
    Baton baton;
    REQUIRE_NOTHROW(baton.wait_for(0));
    constexpr int kRounds = 500;
    std::vector<int> log;  // no lock and no atomics: the baton is the only protection
    std::atomic<int> errors{0};
    {
        std::vector<std::jthread> players;
        for (int side = 0; side < 2; ++side) {
            players.emplace_back([&, side] {
                try {
                    for (int i = 0; i < kRounds; ++i) {
                        baton.wait_for(side);
                        log.push_back(side);
                        baton.pass();
                    }
                } catch (...) {
                    ++errors;
                }
            });
        }
    }
    CHECK(errors.load() == 0);
    REQUIRE(log.size() == 2 * kRounds);
    for (std::size_t i = 0; i < log.size(); ++i) REQUIRE(log[i] == static_cast<int>(i % 2));
}

TEST_CASE("LinkStats keeps the three fields on separate cache lines") {
    const auto max_line = offsetof(LinkStats, max_frame) / 64;
    const auto received_line = offsetof(LinkStats, received) / 64;
    const auto sent_line = offsetof(LinkStats, sent) / 64;
    CHECK(max_line != received_line);
    CHECK(max_line != sent_line);
    CHECK(received_line != sent_line);
    CHECK(alignof(LinkStats) >= 64);  // otherwise offsets say nothing about real lines

    const LinkStats stats;
    CHECK(stats.max_frame == 1500);
    CHECK(stats.received.load() == 0);
    CHECK(stats.sent.load() == 0);
}
