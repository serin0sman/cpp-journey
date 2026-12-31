#pragma once
// Lesson 12: compile time. Everything here is edited in this file.

#include <concepts>
#include <cstddef>  // std::size_t
#include <ratio>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

// Exercise 1. How often `wanted` occurs in `text`. Also usable at compile time.
constexpr std::size_t count_char(std::string_view text, char wanted) {
    (void)text;
    (void)wanted;
    return 0;  // TODO
}

// Exercise 2. long long for every integral type, double for every
// floating-point type, T itself for anything else.
template <class T>
using widened_t = void;  // TODO

// Exercise 3. The number of bytes of data in `value`:
//   arithmetic types                    sizeof the type
//   text (converts to std::string_view) the number of characters
//   containers such as std::vector      element count * sizeof one element
template <class T>
std::size_t byte_count(const T& value) {
    // YOUR TASK
    (void)value;
    throw std::logic_error("TODO: byte_count");
}

// Exercise 4. A gear stage is a std::ratio: std::ratio<3, 1> means the output
// turns 3 times per turn of the input.
// YOUR TASK: the ratio of two stages one after the other.
template <class First, class Second>
using train_ratio = std::ratio<1>;  // TODO

// YOUR TASK: "num:den" of a ratio, for example "3:4".
template <class R>
std::string ratio_text() {
    throw std::logic_error("TODO: ratio_text");
}

// YOUR TASK: true when the ratio R is greater than 1.
template <class R>
inline constexpr bool speeds_up = false;  // TODO

// Exercise 5. Screen and Map are tags: no data, only a name.
struct Screen {};
struct Map {};

template <class Space>
struct Point {
    int x{};
    int y{};
};

template <class Space>
struct Offset {
    int dx{};
    int dy{};
};

// YOUR TASK:
//   point - point   -> the Offset that leads from b to a
//   point + offset  -> the moved Point (not declared yet)
// Both only within ONE space: mixing Screen and Map must not compile.
template <class SpaceA, class SpaceB>
Offset<SpaceA> operator-(Point<SpaceA> a, Point<SpaceB> b) {  // too permissive
    (void)a;
    (void)b;
    throw std::logic_error("TODO: Point - Point");
}

// Exercise 6.
// YOUR TASK: true when a `const T` has a member area() whose result converts to
// double.
template <class T>
concept HasArea = false;  // TODO

// YOUR TASK: the sum of all areas. Constrain it so that a vector of something
// without area() is rejected.
template <class T>
double total_area(const std::vector<T>& shapes) {
    (void)shapes;
    throw std::logic_error("TODO: total_area");
}
