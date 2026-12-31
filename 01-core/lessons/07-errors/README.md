# 07. Errors
Book: A Tour of C++ (3rd ed) §4.2, §4.3, §4.4, §4.5, §15.4.2 · Builds on: L01, L02, L04, L05 · Prepares: stages 5 and 8 (rejected code, parser errors)

## Coming from other languages
- Many mistakes raise **nothing**: integer division by zero, `v[i]` out of range and signed overflow
  are undefined behaviour. You check first and throw yourself.
- Throw by value, catch by `const&`. Catch the most derived type first; handlers are tried in order.
- Derive your exceptions from the standard ones: `std::invalid_argument` and `std::out_of_range` are
  `std::logic_error`s; `std::overflow_error` is a `std::runtime_error`; all are `std::exception`s.
- There is no `finally` (L08 shows what replaces it).
- If an exception tries to leave a `noexcept` function, the program ends with `std::terminate`.
- Three tools: exception (could not do the job), `std::optional` (absence is normal),
  `assert` (the *programmer* broke a precondition; disabled in `release`).

## Syntax you need
```cpp
throw std::out_of_range("no such seat");             // <stdexcept>
try { board(seat); }
catch (const std::out_of_range& e) { log(e.what()); }
catch (const std::exception&) { throw; }             // `throw;` rethrows

class PumpError : public std::runtime_error {
public:
    PumpError(int pump, const std::string& message)
        : std::runtime_error(message), pump_{pump} {}
    int pump() const noexcept { return pump_; }
private:
    int pump_;
};

int lanes() noexcept;                                // promises never to throw
assert(lanes() > 0 && "a road needs a lane");        // <cassert>, checked at run time
static_assert(sizeof(int) >= 4, "int is too small"); // checked while compiling
std::string label = "lane " + std::to_string(3);     // <string>
```

## Exercises (declarations in `exercises.hpp`, definitions in `exercises.cpp`)
**Write your code in `exercises.cpp`, plus the data members in `exercises.hpp`.** Each thing to write has a `YOUR TASK` comment above it
saying what to do. Go top to bottom. The whole lesson must compile before any test runs.
To run one exercise's tests after building: `./build/debug/lesson07 "[ex1]"`.

1. `checked_divide`: throwing standard exceptions. One failing case is easy to miss (L02).
2. `try_divide`: `try`/`catch` and `std::optional` in a `noexcept` function.
3. `ColourError`: your own exception type carrying data.
4. `parse_colour`: scan a `std::string_view` (L04) and throw the right error. You need your
   `hex_digit_value` from L02 again: put a copy in an unnamed namespace (L01).
5. `describe_colour`: catch by `const&`, `switch` on the kind (L05), `std::to_string`.

## Try it
Add `static_assert(sizeof(Colour) == 1, "too big");` to `exercises.cpp`, build, find your message in
the output, remove it. Then add `#include <cassert>` and `assert(false);` in `checked_divide` and run its test.

## Run
From `01-core/lessons`:
```sh
cmake --preset asan && cmake --build --preset asan --target lesson07 && ctest --preset asan -L L07
```

## Check yourself
1. What is lost if you catch a `ColourError` as `std::runtime_error` *by value*?
2. When would you return `std::optional` instead of throwing?
3. Why must nothing with a side effect go inside `assert(...)`?
