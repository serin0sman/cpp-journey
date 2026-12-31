#include "exercises.hpp"

#include <cmath>

#include <catch2/catch_test_macros.hpp>

namespace {

bool near(double a, double b) { return std::abs(a - b) <= 1e-12; }

template <typename Step>
double error_at_time_one(int steps, Step step) {
    const Oscillator end = integrate({1.0, 0.0}, 1.0, 1.0 / steps, steps, step);
    return std::hypot(end.x - std::cos(1.0), end.v + std::sin(1.0));
}

}  // namespace

TEST_CASE("exercise 1: energy", "[ex1]") {
    CHECK(near(energy({3.0, 4.0}, 2.0), 26.0));
    CHECK(near(energy({0.0, 0.0}, 5.0), 0.0));
}

TEST_CASE("exercise 2: euler_step", "[ex2]") {
    const Oscillator a = euler_step({1.0, 0.0}, 2.0, 0.1);
    CHECK(near(a.x, 1.0));
    CHECK(near(a.v, -0.4));
    const Oscillator b = euler_step({1.0, 1.0}, 1.0, 0.5);
    CHECK(near(b.x, 1.5));
    CHECK(near(b.v, 0.5));
}

TEST_CASE("exercise 3: leapfrog_step", "[ex3]") {
    const Oscillator a = leapfrog_step({1.0, 0.0}, 2.0, 0.1);
    CHECK(near(a.x, 0.98));
    CHECK(near(a.v, -0.396));
    const Oscillator back = leapfrog_step(a, 2.0, -0.1);
    CHECK(near(back.x, 1.0));
    CHECK(near(back.v, 0.0));
}

TEST_CASE("exercise 4: integrate", "[ex4]") {
    const auto walk = [](Oscillator s, double, double dt) { return Oscillator{s.x + dt, s.v + 1.0}; };
    const Oscillator none = integrate({7.0, 8.0}, 1.0, 0.5, 0, walk);
    CHECK(near(none.x, 7.0));
    CHECK(near(none.v, 8.0));
    const Oscillator four = integrate({0.0, 0.0}, 1.0, 0.5, 4, walk);
    CHECK(near(four.x, 2.0));
    CHECK(near(four.v, 4.0));
}

TEST_CASE("exercise 5: max_energy_drift", "[ex5]") {
    CHECK(max_energy_drift({1.0, 0.0}, 1.0, 0.05, 0, euler_step) == 0.0);
    const double leapfrog = max_energy_drift({1.0, 0.0}, 1.0, 0.05, 20000, leapfrog_step);
    CHECK(leapfrog > 1e-4);
    CHECK(leapfrog < 1e-3);
    CHECK(max_energy_drift({1.0, 0.0}, 1.0, 0.05, 2000, euler_step) > 1.0);
}

TEST_CASE("exercise 6: observed_order", "[ex6]") {
    CHECK(near(observed_order(0.4, 0.1), 2.0));
    CHECK(near(observed_order(0.2, 0.1), 1.0));
    CHECK_THROWS_AS(observed_order(0.0, 0.1), std::invalid_argument);
    CHECK_THROWS_AS(observed_order(0.1, -1.0), std::invalid_argument);

    const double euler =
        observed_order(error_at_time_one(200, euler_step), error_at_time_one(400, euler_step));
    CHECK(std::abs(euler - 1.0) < 0.1);
    const double leapfrog = observed_order(error_at_time_one(100, leapfrog_step),
                                           error_at_time_one(200, leapfrog_step));
    CHECK(std::abs(leapfrog - 2.0) < 0.1);
}
