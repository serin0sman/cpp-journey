#include "exercises.hpp"

#include <algorithm>
#include <limits>
#include <numeric>

// YOUR TASK: (exercise 1) each of these four functions has exactly one bug.
// Use a debugger to find it, then fix it.

int mean_temperature(const std::vector<int>& readings) {
    if (readings.empty()) {
        throw std::invalid_argument("no readings");
    }
    const int total = std::accumulate(readings.begin(), readings.end(), 0);
    return static_cast<int>(total / readings.size());
}

void restock(std::vector<Item>& items, int extra) {
    for (auto item : items) {
        item.stock += extra;
    }
}

int best_window(const std::vector<int>& values, std::size_t width) {
    int best = std::numeric_limits<int>::min();
    for (std::size_t start = 0; start + width < values.size(); ++start) {
        int sum = 0;
        for (std::size_t i = start; i < start + width; ++i) {
            sum += values[i];
        }
        best = std::max(best, sum);
    }
    return best;
}

bool has_visited(std::map<std::string, int>& visits, const std::string& name) {
    return visits[name] > 0;
}

// YOUR TASK: (exercise 2)
bool accepts_days_in_month([[maybe_unused]] DaysFn days) {
    throw std::logic_error("TODO: accepts_days_in_month");
}

// Exercise 3 is a template, so it lives in exercises.hpp.

// YOUR TASK: (exercise 4) also edit lesson.cmake.
std::string build_label() {
    throw std::logic_error("TODO: build_label");
}

// YOUR TASK: (exercise 5)
bool accepts_mean([[maybe_unused]] MeanFn mean) {
    throw std::logic_error("TODO: accepts_mean");
}
