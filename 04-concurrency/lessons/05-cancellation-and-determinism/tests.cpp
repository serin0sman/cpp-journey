#include "exercises.hpp"
#include "test_support.hpp"

#include <algorithm>
#include <atomic>
#include <set>
#include <thread>

#include <sched.h>
#ifdef _OPENMP
#include <omp.h>
#endif

#include <catch2/catch_test_macros.hpp>

TEST_CASE("roll_dice is reproducible and in range") {
    const auto first = roll_dice(42, 3, 200);
    REQUIRE(first.size() == 200);
    CHECK(std::all_of(first.begin(), first.end(), [](int v) { return v >= 1 && v <= 6; }));
    CHECK(std::set<int>(first.begin(), first.end()).size() == 6);
    roll_dice(42, 4, 50);
    roll_dice(7, 3, 50);
    CHECK(roll_dice(42, 3, 200) == first);
    CHECK(roll_dice(42, 3, 0).empty());
}

TEST_CASE("roll_dice gives every seed and player pair its own stream") {
    const auto base = roll_dice(1, 2, 64);
    CHECK(roll_dice(1, 3, 64) != base);
    CHECK(roll_dice(2, 2, 64) != base);
    CHECK(roll_dice(2, 1, 64) != base);
}

TEST_CASE("roll_dice does not care which thread asks, or when") {
    std::vector<std::vector<int>> expected;
    for (std::uint32_t p = 0; p < 8; ++p) expected.push_back(roll_dice(99, p, 500));
    std::vector<std::vector<int>> got(8);
    {
        std::vector<std::jthread> threads;
        for (std::uint32_t p = 0; p < 8; ++p) {
            threads.emplace_back([&got, p] {
                try {
                    got[p] = roll_dice(99, p, 500);
                } catch (...) {
                }
            });
        }
    }
    CHECK(got == expected);
}

TEST_CASE("process_until_stopped visits everything when nobody stops it") {
    const std::vector<int> items{4, 5, 6};
    std::vector<int> seen;
    CHECK(process_until_stopped({}, items, [&](int v) { seen.push_back(v); }) == 3);
    CHECK(seen == items);
}

TEST_CASE("process_until_stopped checks the token before each item") {
    const std::vector<int> items{1, 2, 3, 4, 5};
    std::stop_source source;
    std::vector<int> seen;
    const auto visit = [&](int v) {
        seen.push_back(v);
        if (v == 3) source.request_stop();
    };
    CHECK(process_until_stopped(source.get_token(), items, visit) == 3);
    CHECK(seen == std::vector<int>{1, 2, 3});
    CHECK(process_until_stopped(source.get_token(), items, visit) == 0);
    CHECK(seen.size() == 3);
}

TEST_CASE("Answer gives back a value that was set earlier, stop or not") {
    Answer answer;
    answer.set(5);
    std::stop_source source;
    CHECK(answer.wait(source.get_token()) == 5);
    source.request_stop();
    CHECK(answer.wait(source.get_token()) == 5);
    CHECK(answer.waiting() == 0);
}

TEST_CASE("Answer wakes a waiter when the value arrives") {
    Answer answer;
    REQUIRE(answer.waiting() == 0);
    std::optional<int> got;
    bool blocked = false;
    {
        const std::jthread waiter([&](std::stop_token stop) {
            try {
                got = answer.wait(stop);
            } catch (...) {
            }
        });
        blocked = eventually([&] { return answer.waiting() == 1; });
        answer.set(8);
    }
    CHECK(blocked);
    CHECK(got == 8);
}

TEST_CASE("Answer stops waiting when a stop is requested") {
    Answer answer;
    REQUIRE(answer.waiting() == 0);
    std::optional<int> got = -1;
    bool blocked = false;
    {
        std::jthread waiter([&](std::stop_token stop) {
            try {
                got = answer.wait(stop);
            } catch (...) {
            }
        });
        blocked = eventually([&] { return answer.waiting() == 1; });
        waiter.request_stop();
    }
    CHECK(blocked);
    CHECK_FALSE(got.has_value());
    CHECK(answer.waiting() == 0);
}

namespace {
std::vector<int> system_cpus() {
    cpu_set_t set;
    CPU_ZERO(&set);
    std::vector<int> cpus;
    if (sched_getaffinity(0, sizeof set, &set) != 0) return cpus;
    for (int c = 0; c < CPU_SETSIZE; ++c) {
        if (CPU_ISSET(c, &set)) cpus.push_back(c);
    }
    return cpus;
}
}  // namespace

TEST_CASE("allowed_cpus reports the affinity of the calling thread") {
    CHECK(allowed_cpus() == system_cpus());
    CHECK_FALSE(allowed_cpus().empty());
}

TEST_CASE("pin_this_thread moves only the calling thread") {
    const auto before = system_cpus();
    REQUIRE_FALSE(before.empty());
    for (const int cpu : {before.front(), before.back()}) {
        bool ok = false;
        int running_on = -1;
        std::vector<int> inside;
        {
            const std::jthread worker([&] {
                try {
                    ok = pin_this_thread(cpu);
                    running_on = sched_getcpu();
                    inside = system_cpus();
                } catch (...) {
                }
            });
        }
        CHECK(ok);
        CHECK(running_on == cpu);
        CHECK(inside == std::vector<int>{cpu});
    }
    CHECK(system_cpus() == before);
}

TEST_CASE("pin_this_thread refuses impossible CPU numbers") {
    const auto before = system_cpus();
    CHECK_FALSE(pin_this_thread(-1));
    CHECK_FALSE(pin_this_thread(CPU_SETSIZE));
    CHECK(system_cpus() == before);
}

TEST_CASE("omp_total scores every value once on the requested number of threads") {
    std::vector<int> values(10'000);
    for (std::size_t i = 0; i < values.size(); ++i) values[i] = static_cast<int>(i);

#ifdef _OPENMP
    omp_set_dynamic(0);  // do not let the runtime shrink the team on a busy machine
#endif
    for (const int threads : {1, 3}) {
#ifdef _OPENMP
        const auto team = static_cast<std::size_t>(std::min(threads, omp_get_thread_limit()));
#else
        const std::size_t team = 1;  // built without OpenMP: the pragma is ignored
#endif
        std::mutex mutex;
        std::set<std::thread::id> ids;
        std::atomic<std::size_t> arrived{0};
        std::atomic<int> calls{0};
        const long long total = omp_total(values, threads, [&](int v) -> long long {
            ++calls;
            bool first_on_this_thread = false;
            {
                const std::lock_guard lock{mutex};
                first_on_this_thread = ids.insert(std::this_thread::get_id()).second;
            }
            // Each thread's first call waits for the rest of the team, so that with any
            // schedule one quick thread cannot do all the work before the others start.
            if (first_on_this_thread) {
                ++arrived;
                eventually([&] { return arrived.load() >= team; });
            }
            return static_cast<long long>(v) * 1'000'000;
        });
        CHECK(total == 49'995'000LL * 1'000'000);
        CHECK(calls.load() == 10'000);
        CHECK(ids.size() == team);
    }
}
