# 01. Floating point

**Book:** read *A Tour of C++* (3rd ed.) §17.1–17.3, §17.7 first. The lesson adds what you need beyond it.
Book: A Tour of C++ (3rd ed) §1.4, §17.2, §17.7 · Builds on: 01-core L02, L07 · Prepares: stages 3–5 (diagnostics, tolerances)

## Coming from other languages
- `double` is the same IEEE-754 type as Python's `float`: about 16 decimal digits, not exact decimals.
- `==` compares every bit. Decide what "close" means: absolute tolerance near zero, relative elsewhere.
- Subtracting nearly equal numbers throws away the leading digits (*cancellation*).
- `(a + b) + c` need not equal `a + (b + c)`, so the order of a sum matters.
- NaN is unequal to everything, itself included. Dividing a `double` by zero gives inf or NaN, not an exception.
- `-ffast-math` lets the compiler reorder your arithmetic. Leave it off.

## Syntax you need
```cpp
#include <cmath>    // std::abs std::sqrt std::isnan std::isinf std::nextafter std::copysign
#include <limits>   // std::numeric_limits<float>::infinity(), ::epsilon()
#include <span>     // a non-owning view of contiguous elements
float total_mass(std::span<const float> crates);   // accepts a vector or an array
for (float crate : crates) { }
std::pair<int, int> ends{3, 9};                    // <utility>; ends.first, ends.second
```

## Exercises (declarations in `exercises.hpp`, definitions in `exercises.cpp`)
1. `close_enough`: a tolerance comparison that also behaves for NaN and infinity.
2. `gap_above`: how far apart neighbouring `double`s are (`std::nextafter`).
3. `root_gap`: an expression that cancels badly as written. Rearrange the algebra.
4. `quadratic_roots`: the school formula cancels for one of the roots. `std::copysign` helps.
5. `compensated_sum`: Kahan–Babuška (Neumaier) summation. Look the method up.

## Run
From `05-domain/lessons`:
```sh
cmake --preset debug && cmake --build --preset debug --target lesson01 && ctest --preset debug -L L01
```

## Check yourself
1. Why is a single fixed tolerance wrong for both very large and very small values?
2. What does machine epsilon measure?
3. Which compiler option would silently delete a compensation term, and why?
