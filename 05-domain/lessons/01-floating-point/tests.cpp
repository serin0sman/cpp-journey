#include "exercises.hpp"

#include <cmath>
#include <limits>
#include <vector>

#include <catch2/catch_test_macros.hpp>

namespace {

void check_relative(double actual, double expected, double tolerance) {
    INFO("actual " << actual << ", expected " << expected);
    CHECK(std::abs(actual - expected) <= tolerance * std::abs(expected));
}

}  // namespace

TEST_CASE("exercise 1: close_enough", "[ex1]") {
    constexpr double inf = std::numeric_limits<double>::infinity();
    constexpr double nan = std::numeric_limits<double>::quiet_NaN();
    CHECK(close_enough(1.0, 1.0, 0.0, 0.0));
    CHECK(close_enough(0.1 + 0.2, 0.3, 0.0, 1e-12));
    CHECK_FALSE(close_enough(0.1 + 0.2, 0.3, 0.0, 0.0));
    CHECK(close_enough(1e-12, 0.0, 1e-9, 0.0));
    CHECK_FALSE(close_enough(1e-12, 0.0, 0.0, 1e-9));
    CHECK(close_enough(1e12, 1e12 + 1.0, 0.0, 1e-9));
    CHECK_FALSE(close_enough(1.0, 1.1, 1e-3, 1e-3));
    CHECK_FALSE(close_enough(nan, nan, 1.0, 1.0));
    CHECK(close_enough(inf, inf, 0.0, 0.0));
    CHECK_FALSE(close_enough(inf, -inf, 1.0, 1.0));
    CHECK_FALSE(close_enough(inf, 1e300, 0.0, 1e-9));
}

TEST_CASE("exercise 2: gap_above", "[ex2]") {
    CHECK(gap_above(1.0) == std::numeric_limits<double>::epsilon());
    CHECK(gap_above(0x1p53) == 2.0);
    CHECK(gap_above(0.0) == std::numeric_limits<double>::denorm_min());
    CHECK(gap_above(-2.0) == std::numeric_limits<double>::epsilon());
}

TEST_CASE("exercise 3: root_gap survives cancellation", "[ex3]") {
    check_relative(root_gap(0.0), 1.0, 1e-14);
    check_relative(root_gap(1.0), 0.41421356237309505, 1e-14);
    check_relative(root_gap(1e12), 4.99999999999875e-7, 1e-14);
    check_relative(root_gap(1e16), 5e-9, 1e-14);
}

TEST_CASE("exercise 4: quadratic_roots keeps the small root", "[ex4]") {
    const auto check = [](double a, double b, double c, double low, double high) {
        INFO("a=" << a << " b=" << b << " c=" << c);
        const auto roots = quadratic_roots(a, b, c);
        check_relative(roots.first, low, 1e-12);
        check_relative(roots.second, high, 1e-12);
    };
    check(1.0, -5.0, 6.0, 2.0, 3.0);
    check(2.0, 0.0, -8.0, -2.0, 2.0);
    check(-1.0, 3.0, -2.0, 1.0, 2.0);
    check(1.0, -5.0, 0.0, 0.0, 5.0);
    check(1.0, -1e8, 1.0, 1e-8, 1e8);
    check(1.0, 1e8, 1.0, -1e8, -1e-8);
}

TEST_CASE("exercise 5: compensated_sum", "[ex5]") {
    CHECK(compensated_sum(std::vector<double>{}) == 0.0);
    CHECK(compensated_sum(std::vector<double>{1.0, 2.0, 3.0}) == 6.0);

    const std::vector<double> tenths(1'000'000, 0.1);
    CHECK(std::abs(compensated_sum(tenths) - 100000.0) <= 1e-9);

    std::vector<double> tiny(10001, 1e-16);
    tiny.front() = 1.0;
    CHECK(std::abs(compensated_sum(tiny) - (1.0 + 1e-12)) <= 1e-15);

    CHECK(compensated_sum(std::vector<double>{1.0, 1e100, 1.0, -1e100}) == 2.0);
}
