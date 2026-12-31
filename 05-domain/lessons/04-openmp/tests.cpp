#include "exercises.hpp"

#include <cmath>
#include <stdexcept>

#include <omp.h>

#include <catch2/catch_test_macros.hpp>

TEST_CASE("exercise 1: team_size", "[ex1]") {
    omp_set_dynamic(0);
    CHECK(team_size(1) == 1);
    CHECK(team_size(3) == 3);
    CHECK(team_size(8) == 8);
}

TEST_CASE("exercise 2: square_into", "[ex2]") {
    std::vector<double> in(1000);
    for (std::size_t i = 0; i < in.size(); ++i) in[i] = static_cast<double>(i) - 500.0;
    std::vector<double> out(in.size(), -1.0);
    square_into(in, out, 4);
    for (std::size_t i = 0; i < in.size(); ++i) REQUIRE(out[i] == in[i] * in[i]);
    std::vector<double> small(3);
    CHECK_THROWS_AS(square_into(in, small, 2), std::invalid_argument);
}

TEST_CASE("exercise 3: count_primes", "[ex3]") {
    CHECK(count_primes(0, 2) == 0);
    CHECK(count_primes(2, 2) == 0);
    CHECK(count_primes(3, 2) == 1);
    CHECK(count_primes(100, 4) == 25);
    CHECK(count_primes(100000, 8) == 9592);
}

TEST_CASE("exercise 4: repeatable_sum", "[ex4]") {
    std::vector<double> values(100003);
    double plain = 0.0;
    double size = 0.0;
    for (std::size_t i = 0; i < values.size(); ++i) {
        values[i] = std::sin(static_cast<double>(i)) * std::pow(10.0, static_cast<double>(i % 12));
        plain += values[i];
        size += std::abs(values[i]);
    }
    const double one = repeatable_sum(values, 1);
    CHECK(std::abs(one - plain) <= 1e-9 * size);
    for (int threads : {2, 3, 5, 8, 16}) {
        INFO("threads: " << threads);
        CHECK(repeatable_sum(values, threads) == one);
    }
    CHECK(repeatable_sum(std::vector<double>{}, 4) == 0.0);
}

TEST_CASE("exercise 5: scaling_table", "[ex5]") {
    const std::vector<int> threads{1, 2, 8};
    const std::vector<double> seconds{8.0, 4.0, 2.0};
    const auto rows = scaling_table(threads, seconds);
    REQUIRE(rows.size() == 3);
    CHECK(rows[1].threads == 2);
    CHECK(rows[1].seconds == 4.0);
    CHECK(rows[1].speedup == 2.0);
    CHECK(rows[1].efficiency == 1.0);
    CHECK(rows[2].speedup == 4.0);
    CHECK(rows[2].efficiency == 0.5);
    CHECK_THROWS_AS(scaling_table(std::vector<int>{}, std::vector<double>{}), std::invalid_argument);
    CHECK_THROWS_AS(scaling_table(threads, std::vector<double>{1.0}), std::invalid_argument);
    CHECK_THROWS_AS(scaling_table(std::vector<int>{2}, std::vector<double>{1.0}), std::invalid_argument);
    CHECK_THROWS_AS(scaling_table(std::vector<int>{1}, std::vector<double>{0.0}), std::invalid_argument);
}
