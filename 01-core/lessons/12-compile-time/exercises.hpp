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

// HOW TO USE THIS FILE
// You write your code here. Do the YOUR TASK blocks from top to bottom,
// replacing the placeholder lines (`(void)...`, `throw ...`, `// TODO`).
// Add any #include you need at the top.

// Exercise 1. How often `wanted` occurs in `text`. Also usable at compile time.
// ---- YOUR TASK (exercise 1): count_char ---------------------------------
// Takes:   text (std::string_view). wanted (char)
// Returns: std::size_t, how many times wanted is in text
// Do:      Replace `return 0;` with a loop and keep `constexpr`.
constexpr std::size_t count_char(std::string_view text, char wanted) {
    (void)text;
    (void)wanted;
    return 0;  // TODO
}

// Exercise 2. long long for every integral type, double for every
// floating-point type, T itself for anything else.
// ---- YOUR TASK (exercise 2): widened_t ----------------------------------
// Takes:   T (a type)
// Returns: a type, long long if T is an integer type, double if
//          floating-point, otherwise T
// Hint:    std::conditional_t, std::is_integral_v, std::is_floating_point_v
//          (from <type_traits>).
template <class T>
using widened_t = void;  // TODO

// Exercise 3. The number of bytes of data in `value`:
//   arithmetic types                    sizeof the type
//   text (converts to std::string_view) the number of characters
//   containers such as std::vector      element count * sizeof one element
// ---- YOUR TASK (exercise 3): byte_count ---------------------------------
// Takes:   value (const T&): a number, text or a container
// Returns: std::size_t, the number of bytes of data in it
// Do:      Use `if constexpr`, in this order:
//          1. a number (std::is_arithmetic_v<T>): sizeof(T)
//          2. text (converts to std::string_view): number of characters
//          3. otherwise: element count * sizeof(typename T::value_type)
// Example: byte_count("hello") is 5
template <class T>
std::size_t byte_count(const T& value) {
    (void)value;
    throw std::logic_error("TODO: byte_count");
}

// Exercise 4. A gear stage is a std::ratio: std::ratio<3, 1> means the output
// turns 3 times per turn of the input.
// ---- YOUR TASK (exercise 4): train_ratio --------------------------------
// Takes:   First, Second (two std::ratio types)
// Returns: a std::ratio type, the two multiplied
// Example: 3:1 then 1:4 gives 3:4
// Hint:    std::ratio_multiply (from <ratio>).
template <class First, class Second>
using train_ratio = std::ratio<1>;  // TODO

// ---- YOUR TASK (exercise 4): ratio_text ---------------------------------
// Takes:   R (a std::ratio type)
// Returns: std::string such as "3:4"
// Hint:    R::num, R::den and std::to_string.
template <class R>
std::string ratio_text() {
    throw std::logic_error("TODO: ratio_text");
}

// ---- YOUR TASK (exercise 4): speeds_up ----------------------------------
// Takes:   R (a std::ratio type)
// Returns: bool, true if R is greater than 1
// Hint:    Compare R::num with R::den.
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

// ---- YOUR TASK (exercise 5): Point - Point and Point + Offset -----------
// Takes:   a, b (Point): two points
// Returns: Offset, the step from b to a (dx = a.x - b.x, same for dy)
// Do:      1. Use one template parameter, Space, for both points, so spaces
//             cannot mix.
//          2. Also add operator+ taking a Point<Space> and an
//             Offset<Space>, returning the moved Point<Space>.
// Example: {7, 2} - {3, 5} is dx 4, dy -3
template <class SpaceA, class SpaceB>
Offset<SpaceA> operator-(Point<SpaceA> a, Point<SpaceB> b) {  // too permissive
    (void)a;
    (void)b;
    throw std::logic_error("TODO: Point - Point");
}

// Exercise 6.
// ---- YOUR TASK (exercise 6): HasArea ------------------------------------
// Takes:   T (a type)
// Returns: true if a `const T` has area() with a result convertible to
//          double
// Hint:    Use a requires-expression with a `{ expression } -> concept`
//          requirement; std::convertible_to is in <concepts>.
template <class T>
concept HasArea = false;  // TODO

// ---- YOUR TASK (exercise 6): total_area ---------------------------------
// Takes:   shapes (const std::vector<T>&)
// Returns: double, the sum of their area()
// Do:      Only accept a T that satisfies HasArea.
// Hint:    template <HasArea T>
template <class T>
double total_area(const std::vector<T>& shapes) {
    (void)shapes;
    throw std::logic_error("TODO: total_area");
}
