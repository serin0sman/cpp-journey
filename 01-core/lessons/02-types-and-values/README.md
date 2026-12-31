# 02. Types and values
Book: A Tour of C++ (3rd ed) §1.4, §1.6, §1.8, §17.7 · Builds on: L01 · Prepares: stage 1 (unit conversions)

## Coming from other languages
- Integers have a fixed width. Here `int` is 32 bits and `long long` 64. There are no big integers.
- **Signed overflow is undefined behaviour**: not a wrap, not an exception. The optimiser assumes it
  never happens. `unsigned` arithmetic wraps around modulo 2^32 (64-bit types: 2^64), silently.
- `int / int` is an `int`, truncated toward zero. `%` takes the sign of the left side.
- Mixed signed and unsigned operands are converted to one type **before** the operator runs (types
  narrower than `int` become `int` first). If the
  unsigned type is at least as wide, the signed value becomes unsigned: `-1 < 1u` is `false`. A wider
  signed type that holds every unsigned value wins instead: `-1LL < 1u` is `true`. The type you store
  the result in is applied afterwards. `std::size_t` is unsigned.
- A local declared as `int n;` has no value yet. Reading it before assigning one is undefined
  behaviour, not merely an unpredictable number. `int n{};` starts it at zero.
- `{}` initialisation also rejects *narrowing* (losing information): `int k{2.5};` does not compile,
  `int k = 2.5;` compiles and drops the `.5`. (For a non-constant value `g++` only warns.)
- `auto` picks one static type at compile time. It is not dynamic typing.
- `char` is a small integer: character arithmetic gives numbers.

## Syntax you need
```cpp
int count{};                              // zero
const double ratio{1.5};                  // cannot be reassigned
auto huge = 10'000'000'000LL;             // long long; ' only separates digits
auto rough = static_cast<int>(ratio);     // explicit conversion, truncates
#include <limits>
std::numeric_limits<short>::max();        // largest short; also ::min()

for (int i = 0; i < 3; ++i) { /* ... */ }
while (count > 0) { --count; }
if (count == 0 || !ready) { /* ... */ } else { /* ... */ }
switch (key) {                            // integers, chars and enums only
    case 'q': case 'Q': return false;     // without return/break, execution falls through
    default: return true;
}
```
The book only gets to `static_cast` in §5.2.3; see also cppreference, "static_cast conversion".

## Exercises (in `exercises.cpp`; the exact contracts are in `exercises.hpp`)
**Write your code in `exercises.cpp`.** Each thing to write has a `YOUR TASK` comment above it
saying what to do. Go top to bottom. The whole lesson must compile before any test runs.
To run one exercise's tests after building: `./build/debug/lesson02 "[ex1]"`.

1. `average`: integer division and overflow both lurk. Which type should the arithmetic happen in?
2. `difference`: unsigned subtraction cannot go negative. Convert first.
3. `sum_up_to`: a `for` loop and a wide enough accumulator.
4. `hex_digit_value`: `char` ranges, `if` or `switch`. You reuse this in L07.
5. `percent_of`: order of operations, and the width of the intermediate value.
6. `add_would_overflow`: decide without triggering the undefined behaviour.

## Run
From `01-core/lessons`:
```sh
cmake --preset debug && cmake --build --preset debug --target lesson02 && ctest --preset debug -L L02
cmake --preset asan  && cmake --build --preset asan  --target lesson02 && ctest --preset asan  -L L02
```
Always finish with the `asan` run: it stops on signed overflow even when the answer looks right.

## Check yourself
1. `auto x = 7 / 2 * 1.0;` What are the type and value of `x`, and why?
2. What is `0u - 1u`? What is wrong with `for (auto i = v.size() - 1; i >= 0; --i)` (`size()` is a `size_t`)?
3. Why can a test pass in `debug` and the same code still be broken?
