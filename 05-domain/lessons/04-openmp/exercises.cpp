#include "exercises.hpp"

#include <stdexcept>

#include <omp.h>

// Put the parameter names back as you write each function.

int team_size(int /*requested*/) {
    // YOUR TASK:
    throw std::logic_error("TODO: team_size");
}

void square_into(std::span<const double> /*in*/, std::span<double> /*out*/, int /*threads*/) {
    // YOUR TASK:
    throw std::logic_error("TODO: square_into");
}

int count_primes(int /*limit*/, int /*threads*/) {
    // YOUR TASK:
    throw std::logic_error("TODO: count_primes");
}

double repeatable_sum(std::span<const double> /*values*/, int /*threads*/) {
    // YOUR TASK:
    throw std::logic_error("TODO: repeatable_sum");
}

std::vector<ScalingRow> scaling_table(std::span<const int> /*threads*/,
                                      std::span<const double> /*seconds*/) {
    // YOUR TASK:
    throw std::logic_error("TODO: scaling_table");
}
