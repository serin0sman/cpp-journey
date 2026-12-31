#pragma once
// Lesson 06 (module 02): measurement and statistics.

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <utility>
#include <vector>

// Exercise 1. Measures elapsed time with any clock that has the <chrono> shape
// (time_point and a static now()). Starts when constructed.
template <typename Clock>
class Stopwatch {
public:
    Stopwatch() {
        // YOUR TASK: (exercise 1)
        throw std::logic_error("TODO: Stopwatch");
    }

    // Time since the start or the last lap(). Does not restart.
    std::chrono::nanoseconds elapsed() const {
        // YOUR TASK: (exercise 1)
        throw std::logic_error("TODO: Stopwatch::elapsed");
    }

    // Returns elapsed() and restarts from the same instant, so that no time is
    // lost between laps.
    std::chrono::nanoseconds lap() {
        // YOUR TASK: (exercise 1)
        throw std::logic_error("TODO: Stopwatch::lap");
    }

private:
    typename Clock::time_point start_{};
};

// Exercise 2. Nearest-rank percentile: the smallest sample such that at least
// `percent` % of all samples are <= it; percent 0 gives the minimum.
// Throws std::invalid_argument if there are no samples or percent is outside
// 0..100.
double nearest_rank(std::vector<double> samples, int percent);

// Exercise 3. Straight lines between the (x, y) points of `table`, which is
// sorted by strictly increasing x. Outside the table, the nearest end's y.
// Throws std::invalid_argument if the table is empty.
double interpolate(const std::vector<std::pair<double, double>>& table, double x);

// Exercise 4. Estimates by simulation the chance that among `people` random
// birthdays in a year of `days` days at least two coincide. Requires days >= 1,
// trials >= 1. The same arguments always give the same result.
double collision_rate(std::uint64_t seed, int days, int people, int trials);

// Exercise 5. Exact two-sided p-value for a fair coin: the probability that
// `tosses` tosses give a number of heads at least as far from tosses / 2 as
// `heads` is. Throws std::invalid_argument unless 0 <= heads <= tosses.
// Must work up to 1000 tosses.
double coin_p_value(int heads, int tosses);

// Exercise 6. Two-sided permutation test: could the difference between the means
// of `a` and `b` be the luck of who landed in which group? Pool all the values.
// `rounds` times, shuffle the pool with one std::mt19937_64 seeded by `seed` and
// take the first a.size() values as group a and the rest as group b. Count the
// rounds in which |mean(a) - mean(b)| is at least as large as for the real groups;
// a split that is mathematically just as large counts even if rounding makes it
// differ in the last digits. Returns (count + 1) / (rounds + 1): the real split is
// one possibility too, so p is never 0.
// Throws std::invalid_argument if a group is empty or rounds < 1.
double permutation_p_value(const std::vector<double>& a, const std::vector<double>& b,
                           std::uint64_t seed, int rounds);
