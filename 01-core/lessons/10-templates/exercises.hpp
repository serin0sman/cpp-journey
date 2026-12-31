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

// HOW TO USE THIS FILE
// You write your code here. Do the YOUR TASK blocks from top to bottom,
// replacing the placeholder lines (`(void)...`, `throw ...`, `// TODO`).
// Add any #include you need at the top.

// Exercise 1. The largest element, or an empty optional for an empty vector.
// Elements can be copied, and the only comparison they promise is operator<.
// ---- YOUR TASK (exercise 1): largest ------------------------------------
// Takes:   items (const std::vector<T>&)
// Returns: std::optional<T>, the largest element, or std::nullopt if empty
// Do:      Compare only with `<`.
template <class T>
std::optional<T> largest(const std::vector<T>& items) {
    (void)items;
    throw std::logic_error("TODO: largest");
}

// Exercise 2. `text` written N times in a row: repeat<3>("ab") is "ababab".
// ---- YOUR TASK (exercise 2): repeat -------------------------------------
// Takes:   text (std::string_view). N (template argument): how many times
// Returns: std::string, text written N times
// Example: repeat<3>("ab") is "ababab"
template <std::size_t N>
std::string repeat(std::string_view text) {
    (void)text;
    throw std::logic_error("TODO: repeat");
}

// Exercise 3. A stack with room for exactly N items, stored inside the object.
template <class T, std::size_t N>
class FixedStack {
public:
    // ---- YOUR TASK (exercise 3): FixedStack::push -----------------------
    // Takes:   item (const T&)
    // Returns: bool, false if it already holds N items. Otherwise store
    //          item and return true.
    // Do:      First add private members: a std::array<T, N> (from <array>)
    //          and a std::size_t count starting at 0.
    bool push(const T& item) {  // false, and nothing changes, when full
        (void)item;
        throw std::logic_error("TODO: FixedStack::push");
    }
    // ---- YOUR TASK (exercise 3): FixedStack::pop ------------------------
    // Takes:   nothing
    // Returns: std::optional<T>, the newest item, removed, or std::nullopt
    //          if empty
    std::optional<T> pop() {  // newest item; empty optional when empty
        throw std::logic_error("TODO: FixedStack::pop");
    }
    // ---- YOUR TASK (exercise 3): FixedStack::size -----------------------
    // Takes:   nothing
    // Returns: std::size_t, how many items are held
    std::size_t size() const { throw std::logic_error("TODO: FixedStack::size"); }
    // ---- YOUR TASK (exercise 3): FixedStack::capacity -------------------
    // Takes:   nothing
    // Returns: std::size_t, N
    static constexpr std::size_t capacity() {
        return 0;  // TODO
    }
};

// Exercise 4. A readable name for a type:
//   int -> "int", double -> "double", std::string -> "string",
//   std::vector<X> -> "list of " + the name of X (for any X, so nesting works),
//   every other type -> "unknown".
// ---- YOUR TASK (exercise 4): Describe -----------------------------------
// Takes:   T (a type), as in Describe<T>::name()
// Returns: std::string, "int", "double", "string", "list of X" for
//          std::vector<X>, otherwise "unknown"
// Do:      1. Make this general version return "unknown".
//          2. Below it, add `template <> struct Describe<int>`, and the
//             same for double and std::string.
//          3. Add `template <class X> struct Describe<std::vector<X>>`,
//             which uses Describe<X>::name().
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

// ---- YOUR TASK (exercise 5): a + b --------------------------------------
// Takes:   a, b (const Vec2<T>&)
// Returns: Vec2<T>, the x values added and the y values added
template <class T>
Vec2<T> operator+(const Vec2<T>& a, const Vec2<T>& b) {
    (void)a;
    (void)b;
    throw std::logic_error("TODO: Vec2 +");
}

// ---- YOUR TASK (exercise 5): a == b -------------------------------------
// Takes:   a, b (const Vec2<T>&)
// Returns: bool, true when both x and y are equal
template <class T>
bool operator==(const Vec2<T>& a, const Vec2<T>& b) {
    (void)a;
    (void)b;
    throw std::logic_error("TODO: Vec2 ==");
}

// ---- YOUR TASK (exercise 5): v * s and s * v ----------------------------
// Takes:   v (const Vec2<T>&). s: a number, maybe of another type than T
// Returns: Vec2<T>, v with both parts multiplied by s
// Do:      Do the README experiment first.
//          1. Give s its own template parameter: template <class T, class
//             S>.
//          2. static_cast each product to T.
//          3. Add a second operator* for s * v.
// Example: Vec2<double>{1.5, -2.0} * 2 is {3.0, -4.0}
template <class T>
Vec2<T> operator*(const Vec2<T>& v, T s) {  // too strict: see the README
    (void)v;
    (void)s;
    throw std::logic_error("TODO: Vec2 * scalar");
}

// ---- YOUR TASK (exercise 5): printing -----------------------------------
// Takes:   out (std::ostream&): where to write. v: the vector
// Returns: std::ostream&, out
// Do:      Write v as (x, y).
template <class T>
std::ostream& operator<<(std::ostream& out, const Vec2<T>& v) {
    (void)out;
    (void)v;
    throw std::logic_error("TODO: Vec2 <<");
}
