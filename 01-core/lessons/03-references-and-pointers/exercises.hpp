#pragma once
// WHERE TO WRITE: exercises.cpp, which has the instructions.
//
// Lesson 03: values, references and pointers. Define these in exercises.cpp.

#include <cstddef>    // std::size_t
#include <stdexcept>

struct Point {
    int x{0};
    int y{0};
};

struct MinMax {
    int min{0};
    int max{0};
};

// Exercise 1. Exchange the values of the caller's two variables.
void swap_values(int& a, int& b);

// Exercise 2. Move the caller's point by (dx, dy).
void translate(Point& p, int dx, int dy);
// Exercise 2. Leave p alone and return a moved copy.
Point translated(const Point& p, int dx, int dy);

// Exercise 3. The smallest and largest of the `size` ints starting at `data`.
// Precondition: size >= 1.
MinMax min_max(const int* data, std::size_t size);

// Exercise 4. A pointer to the FIRST element equal to `target`, or nullptr when
// there is none. When size == 0, data may itself be nullptr.
int* find_first(int* data, std::size_t size, int target);

// Exercise 5. Whichever argument is farther from (0, 0); `a` when equally far.
// Returns the caller's object, not a copy. Coordinates are at most 1'000'000'000
// in magnitude.
Point& farther_from_origin(Point& a, Point& b);
