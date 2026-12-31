#include "exercises.hpp"
#include "test_support.hpp"

#include <atomic>
#include <latch>
#include <numeric>
#include <set>
#include <string>

#include <catch2/catch_test_macros.hpp>

TEST_CASE("run_workers calls every index once, all on distinct threads at once") {
    constexpr std::size_t n = 6;
    std::vector<int> calls(n, 0);
    std::vector<int> saw_everyone(n, 0);
    std::vector<std::thread::id> ids(n);
    std::atomic<std::size_t> arrived{0};

    run_workers(n, [&](std::size_t i) {
        ++calls.at(i);
        ids.at(i) = std::this_thread::get_id();
        ++arrived;
        saw_everyone.at(i) = eventually([&] { return arrived.load() == n; });
    });

    CHECK(calls == std::vector<int>(n, 1));
    CHECK(saw_everyone == std::vector<int>(n, 1));
    const std::set<std::thread::id> distinct(ids.begin(), ids.end());
    CHECK(distinct.size() == n);
    CHECK(distinct.count(std::this_thread::get_id()) == 0);
}

TEST_CASE("run_workers with nothing to do returns without calling") {
    std::atomic<int> calls{0};
    run_workers(0, [&](std::size_t) { ++calls; });
    CHECK(calls.load() == 0);
}

TEST_CASE("slice_sums sums contiguous slices, longer ones first") {
    const std::vector<int> data{1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    CHECK(slice_sums(data, 1) == std::vector<long long>{55});
    CHECK(slice_sums(data, 3) == std::vector<long long>{10, 18, 27});  // sizes 4, 3, 3
    CHECK(slice_sums(data, 4) == std::vector<long long>{6, 15, 15, 19});  // sizes 3, 3, 2, 2
}

TEST_CASE("slice_sums handles large values and more threads than elements") {
    const std::vector<int> big{2'000'000'000, 2'000'000'000, 2'000'000'000};
    CHECK(slice_sums(big, 1) == std::vector<long long>{6'000'000'000LL});
    CHECK(slice_sums(big, 5) ==
          std::vector<long long>{2'000'000'000LL, 2'000'000'000LL, 2'000'000'000LL, 0, 0});
    CHECK(slice_sums({}, 2) == std::vector<long long>{0, 0});

    std::vector<int> many(100'000);
    std::iota(many.begin(), many.end(), 0);
    const auto parts = slice_sums(many, 8);
    REQUIRE(parts.size() == 8);
    CHECK(std::accumulate(parts.begin(), parts.end(), 0LL) == 4'999'950'000LL);
}

TEST_CASE("slice_sums rejects zero threads") {
    REQUIRE_THROWS_AS(slice_sums({1, 2, 3}, 0), std::invalid_argument);
}

TEST_CASE("ThreadGroup counts unjoined threads and join_all is repeatable") {
    std::atomic<int> ran{0};
    ThreadGroup group;
    for (int i = 0; i < 3; ++i) group.spawn([&] { ++ran; });
    CHECK(eventually([&] { return ran.load() == 3; }));
    CHECK(group.pending() == 3);  // finished, but not joined
    group.join_all();
    CHECK(group.pending() == 0);
    group.join_all();
    CHECK(group.pending() == 0);

    group.spawn([&] { ++ran; });  // still usable
    CHECK(group.pending() == 1);
    group.join_all();
    CHECK(ran.load() == 4);
}

TEST_CASE("ThreadGroup destructor waits for its threads") {
    std::atomic<int> finished{0};
    std::latch start{1};
    {
        ThreadGroup group;
        for (int i = 0; i < 4; ++i) {
            group.spawn([&] {
                start.wait();
                ++finished;
            });
        }
        start.count_down();
    }
    CHECK(finished.load() == 4);
}

TEST_CASE("error_from_thread returns null for a function that succeeds, run elsewhere") {
    std::thread::id where{};
    const std::exception_ptr error =
        error_from_thread([&] { where = std::this_thread::get_id(); });
    CHECK(error == nullptr);
    CHECK(where != std::thread::id{});
    CHECK(where != std::this_thread::get_id());
}

namespace {
struct ParseFailure {
    int line;
    std::string what;
};
}  // namespace

TEST_CASE("error_from_thread carries the exception back with its data") {
    const std::exception_ptr error =
        error_from_thread([] { throw ParseFailure{12, "stray comma"}; });
    REQUIRE(error != nullptr);
    try {
        std::rethrow_exception(error);
    } catch (const ParseFailure& failure) {
        CHECK(failure.line == 12);
        CHECK(failure.what == "stray comma");
    }
}
