#pragma once
// Lesson 04: OpenMP. Define these in exercises.cpp. `threads` is at least 1.

#include <span>
#include <vector>

// Exercise 1. The number of threads actually in a parallel region that asked
// for `requested` threads.
int team_size(int requested);

// Exercise 2. out[i] = in[i] * in[i], in parallel. Throws std::invalid_argument
// if the sizes differ.
void square_into(std::span<const double> in, std::span<double> out, int threads);

// Exercise 3. How many primes are smaller than `limit`, counted in parallel.
int count_primes(int limit, int threads);

// Exercise 4. An accurate sum computed in parallel whose result is bit-for-bit
// the same for every thread count.
double repeatable_sum(std::span<const double> values, int threads);

// Exercise 5. One row per measurement; speedup and efficiency are relative to
// the first, which must be the 1-thread run. Throws std::invalid_argument if the
// inputs are empty or differ in length, threads[0] != 1, or a time is not
// positive.
struct ScalingRow {
    int threads{0};
    double seconds{0.0};
    double speedup{0.0};
    double efficiency{0.0};
};

std::vector<ScalingRow> scaling_table(std::span<const int> threads,
                                      std::span<const double> seconds);
