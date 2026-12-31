# 11. Lambdas and algorithms
Book: A Tour of C++ (3rd ed) §7.3.2, §7.3.3, §13.1 to §13.5, §14.1, §14.2, §14.4, §17.3 · Builds on: L02, L04, L10 · Prepares: capstone stage 7 (searching the unit table)

## Coming from other languages
- A lambda says what it captures. `[x]` copies `x` **when the lambda is made**; later changes
  are not seen. `[&x]` refers to `x` and dangles if the lambda outlives it.
- Most algorithms take a pair of iterators, `begin` and `end`, not a container.
- "Not found" is the `end` iterator. Dereferencing it is undefined behaviour.
- `std::remove_if` does not shrink a container. `std::erase_if` (C++20) does.
- `std::accumulate` takes its result type from the starting value you pass.
- A sort comparator must behave like `<`, never like `<=`.
- Views are lazy. A view of a named container does not own it: do not return a view of a local.

## Syntax you need
```cpp
int limit = 3;
auto small = [limit](int n) { return n < limit; };   // copy of limit
auto bump  = [&limit] { ++limit; };                   // reference to limit
auto tick  = [n = 10]() mutable { return ++n; };      // its own state

auto it = std::find_if(v.begin(), v.end(), small);    // <algorithm>
if (it != v.end()) { }
auto k = std::count_if(v.begin(), v.end(), small);    // how many match
std::ranges::sort(v, std::greater<>{});               // <algorithm>, <functional>
auto n = std::accumulate(v.begin(), v.end(), 0LL);    // <numeric>
// 4th argument: how to combine (total so far, next element); the two types may differ
auto len = std::accumulate(names.begin(), names.end(), std::size_t{0},
    [](std::size_t so_far, const std::string& name) { return so_far + name.size(); });

for (int x : v | std::views::take(2)) { }             // <ranges>
for (int x : v | std::views::filter(small)) { }       // only the matches
for (int x : v | std::views::transform([](int n) { return -n; })) { }  // each one changed
// | chains views, left to right
```

## Exercises (in `exercises.hpp` and `exercises.cpp`, easiest first)
**Write your code in `exercises.cpp` (exercise 5 goes in `exercises.hpp`).** Each thing to write has a `YOUR TASK` comment above it
saying what to do. Go top to bottom. The whole lesson must compile before any test runs.
To run one exercise's tests after building: `./build/debug/lesson11 "[ex1]"`.

Use an algorithm or view where one fits.
1. `count_longer_than`: count with a capturing lambda.
2. `find_by_code`: search a table, `std::optional` for "not there" (L04).
3. `sort_for_shelf`: a comparator with a tie-break.
4. `stock_value`: add up. Mind the starting value (L02).
5. `make_counter`: return a lambda that keeps its own state.
6. `even_squares`: a first look at `std::views`.

## Run
From `01-core/lessons`:
```sh
cmake --preset debug && cmake --build --preset debug --target lesson11 && ctest --preset debug -L L11
```

## Check yourself
1. When is capturing by reference safe, and when is it a bug?
2. What does `std::accumulate(v.begin(), v.end(), 0)` give for a vector of `double`, and why?
3. Why can a `std::map` iterator not be used with `std::sort`?
