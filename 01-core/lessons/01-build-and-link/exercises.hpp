#pragma once
// WHERE TO WRITE: exercises.cpp, which has the instructions.
// The one exception is exercise 2 (square), which you write in this file.
//
// Lesson 01. A header holds DECLARATIONS: "this function exists, with this
// signature". A DEFINITION adds the body; most bodies are in exercises.cpp.

#include <stdexcept>  // std::logic_error, thrown by the unfinished stubs

// --- Exercise 1 -------------------------------------------------------------
// The number of seconds in `hours` hours, `minutes` minutes, `seconds` seconds.
int seconds_in(int hours, int minutes, int seconds);

// --- Exercise 2 -------------------------------------------------------------
// `x` multiplied by itself. Defined right here in the header, hence `inline`.
// ---- YOUR TASK (exercise 2): square -------------------------------------
// Takes:   x (int)
// Returns: int, x multiplied by x
// Do:      Write it here in the header and keep the word `inline`.
// Example: square(-3) returns 9
inline int square(int x) {
    return x*x;
}

// --- Exercise 3 -------------------------------------------------------------
namespace shop {

// The price in cents of `quantity` items at `unit_price` cents each.
int line_total(int unit_price, int quantity);

namespace bulk {
// Like shop::line_total, but an order of 10 or more items gets a discount of
// one tenth of the plain total (integer division).
int line_total(int unit_price, int quantity);
}  // namespace bulk

}  // namespace shop

// --- Exercise 4 -------------------------------------------------------------
namespace tally {

// Adds `amount` to a running total that survives between calls.
void add(int amount);

// The running total; 0 before the first add.
int total();

}  // namespace tally
