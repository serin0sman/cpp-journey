#include "exercises.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <algorithm>
#include <numeric>

using Catch::Matchers::WithinAbs;
using namespace std::chrono_literals;

namespace {

// A clock that moves only when the test says so.
struct FakeClock {
    using duration = std::chrono::microseconds;
    using rep = duration::rep;
    using period = duration::period;
    using time_point = std::chrono::time_point<FakeClock>;
    static constexpr bool is_steady = true;
    static inline time_point current{};
    static time_point now() { return current; }
};

}  // namespace

TEST_CASE("exercise 1: Stopwatch reads its clock", "[ex1]") {
    Stopwatch<FakeClock> watch;
    CHECK(watch.elapsed() == 0ns);
    FakeClock::current += 5us;
    CHECK(watch.elapsed() == 5000ns);
    CHECK(watch.lap() == 5000ns);
    CHECK(watch.elapsed() == 0ns);
    FakeClock::current += 2us;
    CHECK(watch.lap() == 2000ns);

    const Stopwatch<std::chrono::steady_clock> real;
    CHECK(real.elapsed() >= 0ns);
}

TEST_CASE("exercise 2: nearest_rank picks a sample", "[ex2]") {
    const std::vector<double> five{40, 15, 50, 20, 35};
    CHECK(nearest_rank(five, 0) == 15);
    CHECK(nearest_rank(five, 5) == 15);
    CHECK(nearest_rank(five, 30) == 20);
    CHECK(nearest_rank(five, 40) == 20);
    CHECK(nearest_rank(five, 50) == 35);
    CHECK(nearest_rank(five, 100) == 50);
    CHECK(nearest_rank({7}, 99) == 7);

    std::vector<double> hundred(100);
    std::iota(hundred.begin(), hundred.end(), 1.0);
    for (int p = 1; p <= 100; ++p) {
        CHECK(nearest_rank(hundred, p) == p);
    }
    CHECK_THROWS_AS(nearest_rank({}, 50), std::invalid_argument);
    CHECK_THROWS_AS(nearest_rank({1}, 101), std::invalid_argument);
    CHECK_THROWS_AS(nearest_rank({1}, -1), std::invalid_argument);
}

TEST_CASE("exercise 3: interpolate follows the table", "[ex3]") {
    const std::vector<std::pair<double, double>> table{{0, 10}, {2, 20}, {10, 0}};
    CHECK(interpolate(table, 0) == 10);
    CHECK(interpolate(table, 2) == 20);
    CHECK(interpolate(table, 10) == 0);
    CHECK_THAT(interpolate(table, 0.5), WithinAbs(12.5, 1e-12));
    CHECK_THAT(interpolate(table, 4), WithinAbs(15.0, 1e-12));
    CHECK(interpolate(table, -3) == 10);
    CHECK(interpolate(table, 99) == 0);
    CHECK(interpolate({{5, 7}}, 100) == 7);
    CHECK_THROWS_AS(interpolate({}, 1), std::invalid_argument);
}

TEST_CASE("exercise 4: collision_rate approaches the birthday odds", "[ex4]") {
    CHECK_THAT(collision_rate(1, 365, 23, 20'000), WithinAbs(0.5073, 0.03));
    CHECK_THAT(collision_rate(2, 10, 4, 20'000), WithinAbs(0.496, 0.03));
    CHECK(collision_rate(3, 365, 1, 100) == 0.0);
    CHECK(collision_rate(3, 5, 6, 100) == 1.0);
    CHECK(collision_rate(4, 365, 23, 5000) == collision_rate(4, 365, 23, 5000));
    bool differs = false;
    for (std::uint64_t seed = 11; seed < 16; ++seed) {
        differs = differs || collision_rate(seed, 365, 23, 5000) != collision_rate(10, 365, 23, 5000);
    }
    CHECK(differs);
}

TEST_CASE("exercise 5: coin_p_value is exact", "[ex5]") {
    CHECK_THAT(coin_p_value(5, 10), WithinAbs(1.0, 1e-12));
    CHECK_THAT(coin_p_value(0, 10), WithinAbs(2.0 / 1024, 1e-12));
    CHECK_THAT(coin_p_value(10, 10), WithinAbs(2.0 / 1024, 1e-12));
    CHECK_THAT(coin_p_value(8, 10), WithinAbs(0.109375, 1e-12));
    CHECK_THAT(coin_p_value(7, 9), WithinAbs(0.1796875, 1e-12));
    CHECK_THAT(coin_p_value(60, 100), WithinAbs(0.056887933640981, 1e-9));
    CHECK_THAT(coin_p_value(530, 1000), WithinAbs(0.062023195098, 1e-9));
    CHECK(coin_p_value(500, 1000) <= 1.0);
    CHECK_THAT(coin_p_value(0, 0), WithinAbs(1.0, 1e-12));
    CHECK_THROWS_AS(coin_p_value(-1, 5), std::invalid_argument);
    CHECK_THROWS_AS(coin_p_value(6, 5), std::invalid_argument);
}

TEST_CASE("exercise 6: permutation_p_value agrees with counting by hand", "[ex6]") {
    const std::vector<double> low{1, 2, 3, 4};
    const std::vector<double> high{11, 12, 13, 14};
    // 2 of the 70 ways to label these eight values are as extreme as this one.
    CHECK_THAT(permutation_p_value(low, high, 1, 20'000), WithinAbs(2.0 / 70, 0.006));
    CHECK_THAT(permutation_p_value(high, low, 2, 20'000), WithinAbs(2.0 / 70, 0.006));
    // Unequal groups: 1 way in 28.
    CHECK_THAT(permutation_p_value({1, 2}, {10, 11, 12, 13, 14, 15}, 3, 20'000),
               WithinAbs(1.0 / 28, 0.006));
    CHECK(permutation_p_value({5, 5, 5}, {5, 5}, 4, 100) == 1.0);
}

TEST_CASE("exercise 6: permutation_p_value is not fooled by rounding", "[ex6]") {
    // 2 ways in 20, but the same three numbers added in another order can differ.
    CHECK_THAT(permutation_p_value({0.3, 0.2, 0.1}, {0.9, 0.8, 0.7}, 5, 20'000),
               WithinAbs(0.1, 0.012));
}

TEST_CASE("exercise 6: permutation_p_value is never zero", "[ex6]") {
    std::vector<double> a(15);
    std::vector<double> b(15);
    std::iota(a.begin(), a.end(), 0.0);
    std::iota(b.begin(), b.end(), 100.0);
    CHECK(permutation_p_value(a, b, 6, 999) == 1.0 / 1000);
}

TEST_CASE("exercise 6: permutation_p_value is reproducible and strict", "[ex6]") {
    const std::vector<double> a{3, 1, 4, 1, 5, 9};
    const std::vector<double> b{2, 7, 1, 8, 2, 8};
    CHECK(permutation_p_value(a, b, 7, 2000) == permutation_p_value(a, b, 7, 2000));
    bool differs = false;
    for (std::uint64_t seed = 11; seed < 16; ++seed) {
        differs = differs || permutation_p_value(a, b, seed, 2000) != permutation_p_value(a, b, 10, 2000);
    }
    CHECK(differs);
    CHECK_THROWS_AS(permutation_p_value({}, b, 1, 10), std::invalid_argument);
    CHECK_THROWS_AS(permutation_p_value(a, {}, 1, 10), std::invalid_argument);
    CHECK_THROWS_AS(permutation_p_value(a, b, 1, 0), std::invalid_argument);
}
