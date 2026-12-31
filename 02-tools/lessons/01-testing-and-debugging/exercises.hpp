#pragma once
// Lesson 01 (module 02): testing and debugging.

#include <cstddef>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

// ---- Exercise 1: planted bugs ------------------------------------------------
// The four functions are already written and each has one bug. These comments
// are the truth; the code in exercises.cpp is not.

struct Item {
    std::string name;
    int stock = 0;
};

// Mean of the readings, truncated toward zero.
// Throws std::invalid_argument if there are none.
int mean_temperature(const std::vector<int>& readings);

// Adds `extra` to the stock of every item.
void restock(std::vector<Item>& items, int extra);

// Largest sum of `width` neighbouring values. Requires 1 <= width <= size.
int best_window(const std::vector<int>& values, std::size_t width);

// True if `name` has at least one recorded visit. Asking changes nothing.
bool has_visited(std::map<std::string, int>& visits, const std::string& name);

// ---- Exercise 2: be the test suite for a function ----------------------------
// Contract of a "days in month" function:
//   * returns the number of days of `month` (1..12) in `year`, Gregorian rules
//   * throws std::out_of_range when `month` is outside 1..12
using DaysFn = int (*)(int year, int month);

// True if you find `days` honouring the contract, false if you catch it
// breaking it. It must return, never throw, whatever `days` does.
bool accepts_days_in_month(DaysFn days);

// ---- Exercise 3: be the test suite for a class --------------------------------
// Contract of a bounded stack type `Stack`:
//   * Stack(std::size_t capacity) starts empty; capacity may be 0
//   * bool push(int): stores the value and returns true; returns false and
//     changes nothing when it already holds `capacity` values
//   * std::optional<int> pop(): removes and returns the newest value;
//     std::nullopt when empty
//   * std::size_t size() const: how many values it holds
//   * two Stack objects never affect each other
template <typename Stack>
bool accepts_bounded_stack() {
    // YOUR TASK: (exercise 3) make Stack objects, drive them, judge them.
    throw std::logic_error("TODO: accepts_bounded_stack");
}

// ---- Exercise 4: build settings come from CMake -------------------------------
// "<APP_NAME> <APP_VERSION> [<APP_BUILD>]", for example "tool 1.2.3 [Debug]".
// All three values are compile definitions that lesson.cmake adds.
std::string build_label();

// ---- Exercise 5: be the test suite for floating-point code --------------------
// Contract of a "mean" function:
//   * returns the arithmetic mean of `values`, computed in double
//   * ordinary rounding is allowed: the result is within 1e-12 times the largest
//     |value| in the input of the true mean
//   * NaN when `values` is empty or contains a NaN
// Judge it with at most 1000 values, each NaN or no larger than 1e100.
using MeanFn = double (*)(const std::vector<double>& values);

// Same rules as exercise 2. The honest implementations add in different orders,
// so their last digits differ.
bool accepts_mean(MeanFn mean);
