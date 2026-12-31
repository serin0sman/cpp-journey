# 06. Operators and literals
Book: A Tour of C++ (3rd ed) §6.4, §6.5.1, §6.5.4, §6.6, §11.5 · Builds on: L02, L03, L05 · Prepares: stages 2 to 4 (literals, arithmetic, comparisons)

## Coming from other languages
- An operator is a function named `operator+` and so on: a member (left operand is `*this`) or a
  free function. Only a free function can have a plain number on the left.
- `==` gives you `!=`. `<=>` gives `<`, `<=`, `>`, `>=`. A **hand-written** `<=>` does not give `==`.
- `<<` is the shift operator, borrowed by streams. Return the stream so calls can chain.
- Operators take `const T&` (or small types by value) and return new values; compound ones such as
  `+=` change the object and return a reference to it.
- Your own literal suffixes must start with `_`.
- `2_KiB.count` does not work: the whole thing is read as one number with the suffix `_KiB.count`
  (the error message names it). Write `(2_KiB).count`.

## Syntax you need
```cpp
bool operator!(const Flag& f) { return !f.on; }               // free function
Page& Page::operator++() { ++number_; return *this; }         // member, prefix ++

std::ostream& operator<<(std::ostream& out, const Flag& f) {  // <ostream>
    return out << (f.on ? "on" : "off");
}

std::strong_ordering order = 'a' <=> 'b';                     // <compare>; test with order < 0
if (auto c = left.rank <=> right.rank; c != 0) { return c; }  // if with an initialiser
auto operator<=>(const Card&) const = default;                // inside a class: member by member

Shout operator""_shout(const char* text, std::size_t size);   // used as "hey"_shout
// For numbers, take `unsigned long long` or `long double`; `int` is not allowed.
using namespace bytes::literals;                              // bring suffixes into scope
```

## Exercises (declarations in `exercises.hpp`, definitions in `exercises.cpp`)
**Write your code in `exercises.cpp`.** Each thing to write has a `YOUR TASK` comment above it
saying what to do. Go top to bottom. The whole lesson must compile before any test runs.
To run one exercise's tests after building: `./build/debug/lesson06 "[ex1]"`.

1. `Vec2` `+=`, `+`, binary `-`, unary `-`: member versus free function.
2. `Vec2 * int` and `int * Vec2`: can one be written in terms of the other?
3. `Vec2` `==` and `<<`.
4. `Version` `==` and `<=>`: a hand-written ordering, because `= default` would get `beta` wrong.
5. `_B`, `_KiB`, `_MiB`: literal operators. Mind `-Wconversion` for the fractional one (L02).

## Run
From `01-core/lessons`:
```sh
cmake --preset asan && cmake --build --preset asan --target lesson06 && ctest --preset asan -L L06
```

## Check yourself
1. Why can't `int * Vec2` be a member function of `Vec2`?
2. What does `<=>` return, and how do you turn that into a `bool`?
3. `1_KiB` and `1.0_KiB` call different functions. What decides which?
