#include "exercises.hpp"

#include <limits>

#include <catch2/catch_test_macros.hpp>

namespace {
constexpr int kMax = std::numeric_limits<int>::max();
constexpr int kMin = std::numeric_limits<int>::min();
}  // namespace

TEST_CASE("exercise 1: average keeps the fraction and never overflows", "[ex1]") {
    CHECK(average(2, 4) == 3.0);
    CHECK(average(1, 2) == 1.5);
    CHECK(average(-1, -2) == -1.5);
    CHECK(average(kMax, kMax) == 2147483647.0);
    CHECK(average(kMin, kMin) == -2147483648.0);
    CHECK(average(kMin, kMax) == -0.5);
}

TEST_CASE("exercise 2: difference of unsigned values can be negative", "[ex2]") {
    CHECK(difference(5u, 3u) == 2);
    CHECK(difference(3u, 5u) == -2);
    CHECK(difference(7u, 7u) == 0);
    CHECK(difference(0u, 4294967295u) == -4294967295LL);
    CHECK(difference(4294967295u, 0u) == 4294967295LL);
}

TEST_CASE("exercise 3: sum_up_to needs more than 32 bits", "[ex3]") {
    CHECK(sum_up_to(0) == 0);
    CHECK(sum_up_to(1) == 1);
    CHECK(sum_up_to(10) == 55);
    CHECK(sum_up_to(100'000) == 5'000'050'000LL);
}

TEST_CASE("exercise 4: hex_digit_value maps characters to numbers", "[ex4]") {
    CHECK(hex_digit_value('0') == 0);
    CHECK(hex_digit_value('9') == 9);
    CHECK(hex_digit_value('a') == 10);
    CHECK(hex_digit_value('f') == 15);
    CHECK(hex_digit_value('A') == 10);
    CHECK(hex_digit_value('F') == 15);
    for (char other : {'g', 'G', ' ', '/', ':', '@', '`', '-'}) {
        INFO("character: '" << other << "'");
        CHECK(hex_digit_value(other) == -1);
    }
}

TEST_CASE("exercise 5: percent_of multiplies before it divides", "[ex5]") {
    CHECK(percent_of(0, 5) == 0);
    CHECK(percent_of(1, 4) == 25);
    CHECK(percent_of(1, 3) == 33);
    CHECK(percent_of(2, 3) == 66);
    CHECK(percent_of(5, 5) == 100);
    CHECK(percent_of(1'500'000'000, 2'000'000'000) == 75);
    CHECK(percent_of(kMax, kMax) == 100);
}

TEST_CASE("exercise 6: add_would_overflow looks before it leaps", "[ex6]") {
    CHECK_FALSE(add_would_overflow(1, 2));
    CHECK_FALSE(add_would_overflow(kMax, 0));
    CHECK_FALSE(add_would_overflow(kMin, 0));
    CHECK_FALSE(add_would_overflow(kMax, kMin));
    CHECK_FALSE(add_would_overflow(kMin + 5, -5));
    CHECK(add_would_overflow(kMax, 1));
    CHECK(add_would_overflow(1, kMax));
    CHECK(add_would_overflow(kMin, -1));
    CHECK(add_would_overflow(kMax, kMax));
    CHECK(add_would_overflow(kMin, kMin));
}
