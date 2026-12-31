# 09. Copy and move
Book: A Tour of C++ (3rd ed) §6.1, §6.2, §16.6 · Builds on: L01, L04, L05, L06, L08 · Prepares: capstone stage 3 (value types), and every later module

## Coming from other languages
- `b = a` **copies the whole object**. It does not give the same object a second name.
- A **move** takes over the other object's insides instead of duplicating them. The source
  is still alive and will be destroyed, but its value is unspecified (a `unique_ptr` is
  guaranteed to be null).
- A moved-from standard container is still valid: you may `clear()` it or assign to it. If
  your function promises to leave it empty, make sure of that yourself.
- `std::move(a)` moves nothing by itself. It only marks `a` as "may be plundered", so that
  a move constructor or move assignment can be chosen.
- A `const` object cannot be moved from: it is copied, silently (a move-only type such as
  `unique_ptr` gives a compile error instead).
- `return local;` already moves or builds in place. Do not write `return std::move(local);`.
- **Rule of five:** if you write a destructor, a copy or a move, decide all five.
  Rule of zero (L08) is better whenever you can have it.
- When a `std::vector` grows and the elements can be copied, it moves them only if the move
  is `noexcept`; otherwise it copies, so a throw cannot lose data. Move-only elements are
  moved either way, and a throwing move then leaves the vector in an unspecified state.

## Syntax you need
```cpp
struct Crate {
    Crate(const Crate& other);                  // copy constructor
    Crate& operator=(const Crate& other);       // copy assignment
    Crate(Crate&& other) noexcept;              // move constructor
    Crate& operator=(Crate&& other) noexcept;   // move assignment
    ~Crate();
};

send(std::move(parcel));                        // <utility>
int old = std::exchange(counter, 0);            // <utility>: new value in, old value out
double* cells = new double[8]{};                // eight zeros on the heap
delete[] cells;                                 // only you can free them
```
`new[]` and `delete[]` appear only in exercise 5. Normally a `std::vector` does this for you.

## Exercises (`exercises.hpp`; definitions in `exercises.cpp`), easiest first
**Write your code in `exercises.cpp`, plus one data member in `exercises.hpp`.** Each thing to write has a `YOUR TASK` comment above it
saying what to do. Go top to bottom. The whole lesson must compile before any test runs.
To run one exercise's tests after building: `./build/debug/lesson09 "[ex1]"`.

1. `take_all`: hand over a whole container without copying its strings.
2. `Mailbox::deliver`: a "sink" parameter that the class keeps.
3. `concatenate`: move elements one by one. Watch the type of your loop variable.
4. `JobQueue`: pass move-only `std::unique_ptr`s through (L08).
5. `Buffer`: the five special members, by hand.

The tests check for copies by looking at **where** a long string's characters live: a move
keeps them in place, a copy puts them somewhere else. That is how this compiler's library
behaves, not a language promise; short strings are stored inside the string object, so
their characters do move.

## Run
From `01-core/lessons`:
```sh
cmake --preset debug && cmake --build --preset debug --target lesson09 && ctest --preset debug -L L09
```
Then once with `asan` in place of `debug`: it catches leaks and double frees in `Buffer`.

## Check yourself
1. After `auto b = std::move(a);` what are you still allowed to do with `a`?
2. Why can copy assignment go wrong on `x = x`, and how do you know yours does not?
3. What changes for a `std::vector<Buffer>` if you remove `noexcept` from the move constructor?
