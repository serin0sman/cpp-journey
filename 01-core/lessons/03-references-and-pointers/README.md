# 03. References and pointers
Book: A Tour of C++ (3rd ed) §1.5, §1.7, §2.2, §3.4 · Builds on: L01, L02 · Prepares: stage 3 (arithmetic operators)

## Coming from other languages
- **A variable is the object, not a name pointing at one.** `b = a;` copies the whole thing, structs
  and containers included. Passing by value copies too.
- Sharing is opt-in and written in the type: `T&` (reference), `T*` (pointer).
- A reference is another name for an existing object. It must be bound at creation, is never null and
  cannot be re-bound: assigning through it assigns to the object.
- A pointer is a value holding an address. It can be re-aimed and can be `nullptr`.
- **No garbage collector keeps a referred-to object alive.** A local dies at its closing brace; a
  reference or pointer to it then *dangles*, and using it is undefined behaviour.
- A built-in array does not know its length once passed to a function: pass pointer and size.

## Syntax you need
```cpp
struct Tank { int litres{0}; bool full{false}; };
void top_up(int& fuel);                 // may modify the caller's variable
void show(const Tank& tank);            // no copy, read-only: the default for class types
int level = 3;
int* p = &level;                        // & takes an address
*p = 4;                                 // * reaches the object
if (p != nullptr) { /* ... */ }

Tank t{10, true};                       // members in order
auto [litres, full] = t;                // structured binding: copies of the members
Tank* handle = &t;  handle->litres = 0; // -> is (*handle).litres
int readings[] = {5, 1, 2};             // an array; `readings` converts to int*; readings + i
```
Rule of thumb: small things (`int`, `double`) by value; bigger things by `const T&`; `T&` when the
function must change the argument; `T*` when "nothing" is a legal answer. Return results by value.

## Exercises (in `exercises.cpp`; the exact contracts are in `exercises.hpp`)
**Write your code in `exercises.cpp`.** Each thing to write has a `YOUR TASK` comment above it
saying what to do. Go top to bottom. The whole lesson must compile before any test runs.
To run one exercise's tests after building: `./build/debug/lesson03 "[ex1]"`.

1. `swap_values`: reference parameters. (`std::swap` exists; write it yourself this once.)
2. `translate` and `translated`: the same job by mutation and by value.
3. `min_max`: walk an array with `std::size_t`, return two answers in a struct.
4. `find_first`: return a pointer into the caller's array, or `nullptr`.
5. `farther_from_origin`: return a reference to a parameter. Watch the arithmetic (uses L02).

## Try it: dangling
In `exercises.cpp` add `int& oops() { int local = 1; return local; }` and build. Read the warning,
then delete it. Why was returning a reference safe in exercise 5?

## Run
From `01-core/lessons`:
```sh
cmake --preset asan && cmake --build --preset asan --target lesson03 && ctest --preset asan -L L03
```
(`asan` catches out-of-bounds and use-after-scope; `debug` works too but stays quiet about them.)

## Check yourself
1. After `int a = 1; int& r = a; int b = r; r = 2;` what are `a` and `b`?
2. What is the difference between `const int* p` and `int* const p`?
3. A function returns `const std::string&` referring to its own local variable. What happens?
