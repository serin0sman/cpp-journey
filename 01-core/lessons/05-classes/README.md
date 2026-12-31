# 05. Classes
Book: A Tour of C++ (3rd ed) §2.3, §2.4, §4.3, §5.2, §6.1.2, §6.1.3 · Builds on: L02, L03, L04 · Prepares: stages 0 to 3 (reading and completing the `Quantity` class)

## Coming from other languages
- `class` members (and base classes) are private by default, `struct` ones public. That is the only
  difference.
- No `self`: members are in scope inside member functions. A trailing `_` marks data members.
- Members are initialised **before** the constructor body runs, in the order they are *declared*.
  Use the member initialiser list; assigning in the body is a second step (and impossible for `const`).
- A one-argument constructor is an implicit conversion unless marked `explicit`.
- A `const` object, or a `const T&`, can only call member functions marked `const`.
- `enum class` values are scoped and never turn into integers by themselves.
- An *invariant* is a promise every constructor establishes and every member function keeps.

## Syntax you need
```cpp
class Lamp {
public:
    explicit Lamp(int watts);          // constructor
    int watts() const;                 // does not modify the object
private:
    const int watts_;                  // set once, in the initialiser list
    bool on_{false};                   // default member initialiser
};

// in the .cpp
Lamp::Lamp(int watts) : watts_{watts} {}
int Lamp::watts() const { return watts_; }
// inside a class:  Door() = default;   asks for the compiler's no-argument constructor

enum class Suit { hearts, spades };
Suit s = Suit::spades;
switch (s) {                           // no default: the compiler warns if a value has no case
    case Suit::hearts: /* ... */ break;
    case Suit::spades: /* ... */ break;
}
```

## Exercises (declarations in `exercises.hpp`, definitions in `exercises.cpp`)
**Write your code in `exercises.cpp`, plus the data members in `exercises.hpp`.** Each thing to write has a `YOUR TASK` comment above it
saying what to do. Go top to bottom. The whole lesson must compile before any test runs.
To run one exercise's tests after building: `./build/debug/lesson05 "[ex1]"`.

1. `Clicker`: `const` member functions. The declaration and the definition must agree.
2. `UserId`: `explicit` and a member initialiser list.
3. `next` and `name`: `enum class` with `switch`.
4. `ClockTime`: choose a representation that keeps the invariant easy. Recall what `%` does with
   negative numbers (L02).
5. `Account`: private data, a `const` member, a `std::vector` handed out by `const&` (L03, L04).
   A deposit the `int` balance cannot hold is refused, without overflowing on the way (L02).
   Notice what the `const` member does to `a = b;`.

## Run
From `01-core/lessons`:
```sh
cmake --preset asan && cmake --build --preset asan --target lesson05 && ctest --preset asan -L L05
```

## Check yourself
1. Why does `history()` return `const std::vector<int>&` and not `std::vector<int>`? And why `const`?
2. One member's initialiser reads a member declared *after* it. What happens, and why does writing
   the initialiser list in declaration order make that mistake easier to see?
3. What does `explicit` forbid, and what does it still allow?
