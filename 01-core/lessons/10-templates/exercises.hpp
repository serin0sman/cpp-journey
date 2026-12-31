#pragma once
// Lesson 10: templates. Everything here is edited in this file.

#include <array>
#include <cstddef>  // std::size_t
#include <optional>
#include <ostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

// Exercise 1. The largest element, or an empty optional for an empty vector.
// Elements can be copied, and the only comparison they promise is operator<.
template <class T>
std::optional<T> largest(const std::vector<T>& items) {
    // YOUR TASK
    (void)items;
    throw std::logic_error("TODO: largest");
}

// Exercise 2. `text` written N times in a row: repeat<3>("ab") is "ababab".
template <std::size_t N>
std::string repeat(std::string_view text) {
    // YOUR TASK
    (void)text;
    throw std::logic_error("TODO: repeat");
}

// Exercise 3. A stack with room for exactly N items, stored inside the object.
template <class T, std::size_t N>
class FixedStack {
public:
    // YOUR TASK: the four functions and the private members.
    bool push(const T& item) {  // false, and nothing changes, when full
        (void)item;
        throw std::logic_error("TODO: FixedStack::push");
    }
    std::optional<T> pop() {  // newest item; empty optional when empty
        throw std::logic_error("TODO: FixedStack::pop");
    }
    std::size_t size() const { throw std::logic_error("TODO: FixedStack::size"); }
    static constexpr std::size_t capacity() {
        return 0;  // TODO
    }
};

// Exercise 4. A readable name for a type:
//   int -> "int", double -> "double", std::string -> "string",
//   std::vector<X> -> "list of " + the name of X (for any X, so nesting works),
//   every other type -> "unknown".
// YOUR TASK: this is the general case; add specialisations below it.
template <class T>
struct Describe {
    static std::string name() { throw std::logic_error("TODO: Describe"); }
};

// Exercise 5. L06's Vec2, for any element type.
template <class T>
struct Vec2 {
    T x{};
    T y{};
};

// YOUR TASK: make these work.
//   a + b     both Vec2<T>
//   a == b    both Vec2<T>
//   v * s     s may be another arithmetic type (an int scaling a Vec2<double>);
//   s * v     the result is a Vec2<T>. (s * v is not declared yet.)
//   out << v  writes "(x, y)"
template <class T>
Vec2<T> operator+(const Vec2<T>& a, const Vec2<T>& b) {
    (void)a;
    (void)b;
    throw std::logic_error("TODO: Vec2 +");
}

template <class T>
bool operator==(const Vec2<T>& a, const Vec2<T>& b) {
    (void)a;
    (void)b;
    throw std::logic_error("TODO: Vec2 ==");
}

template <class T>
Vec2<T> operator*(const Vec2<T>& v, T s) {  // too strict: see the README
    (void)v;
    (void)s;
    throw std::logic_error("TODO: Vec2 * scalar");
}

template <class T>
std::ostream& operator<<(std::ostream& out, const Vec2<T>& v) {
    (void)out;
    (void)v;
    throw std::logic_error("TODO: Vec2 <<");
}
