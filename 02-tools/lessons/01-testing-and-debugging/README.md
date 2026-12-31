# 01. Testing and debugging

**Book:** read *A Tour of C++* (3rd ed.) §4.5 first. The lesson adds what you need beyond it.
Book: A Tour of C++ (3rd ed) §1.8, §4.5 (Catch2, CMake and debuggers are not in the book) · Builds on: core L01, L07, L10 · Prepares: your own benchlab test suite

## Coming from other languages
- No built-in test runner. Tests are ordinary programs: Catch2 is a library, CTest just runs executables.
- Wrong code often raises nothing: unsigned conversion, a by-value loop variable and `map[key]` are silent.
- A debugger needs `-g` and no optimisation: use the `debug` preset.
- A failed `assert` or standard-library check aborts the process. It is not an exception you can catch.
- Never test computed `double`s with `==`: allow a tolerance. NaN is not equal to anything, itself included.

## Syntax you need
```cpp
#include <catch2/catch_test_macros.hpp>
TEST_CASE("a kettle fills", "[kettle]") {
    Kettle k;                                 // set up again for each SECTION
    REQUIRE(k.fill(1.0));                     // failure ends this test
    SECTION("drain") { k.drain(); CHECK(k.litres() == 0); }   // CHECK carries on
    REQUIRE_THROWS_AS(k.fill(-1), std::invalid_argument);
}

using Op = int (*)(int, int);                 // pointer to a function
Op op = &add;  op(1, 2);

#ifndef GREETING                              // fallback if the build defines none
#define GREETING "hello"
#endif
std::string s = std::string(GREETING) + "!";

#include <catch2/matchers/catch_matchers_floating_point.hpp>   // in Catch::Matchers:
REQUIRE_THAT(area, WithinRel(12.566370614, 1e-9));  // margin grows with the size of the values
REQUIRE_THAT(drift, WithinAbs(0.0, 1e-12));         // fixed margin: needed near zero
bool close = WithinAbs(2.0, 1e-9).match(x);         // the same test as a plain bool
std::isnan(x);                                      // <cmath>; x == NaN is always false
```
CMake for a project of your own (benchlab has no unit tests until you add them):
```cmake
add_library(zoo_core src/lion.cpp src/owl.cpp)      # code shared by app and tests
target_include_directories(zoo_core PUBLIC include)
target_compile_definitions(zoo_core PRIVATE "GREETING=\"hi\"")
add_executable(zoo_tests tests/owl_test.cpp)
target_link_libraries(zoo_tests PRIVATE zoo_core Catch2::Catch2WithMain)
catch_discover_tests(zoo_tests TEST_PREFIX "unit.")  # CTest names start with unit.
```
How to fetch Catch2 and load `catch_discover_tests`: read `../../../cmake/Lessons.cmake`.

| To | gdb | lldb |
|---|---|---|
| start | `gdb --args ./prog arg` | `lldb -- ./prog arg` |
| break on a line / on any throw | `break f.cpp:12` / `catch throw` | `b f.cpp:12` / `break set -E c++` |
| run, over, into, resume | `run` `next` `step` `continue` | `run` `next` `step` `continue` |
| call stack, pick a frame | `bt`, `frame 2` | `bt`, `frame select 2` |
| inspect | `print x`, `info locals` | `p x`, `frame variable` |
| stop when a value changes | `watch x` | `watchpoint set variable x` |

One test under a debugger: `gdb --args ./build/debug/lesson01 "exercise 1: restock*"`.

## Exercises
1. Four planted bugs. Find each with the debugger before you change anything.
2. `accepts_days_in_month`: you write the tests; function pointers and exceptions (core L07).
3. `accepts_bounded_stack`: a template (core L10) that tests a class through its operations.
4. `build_label`: values passed in by the build, via `lesson.cmake` and preprocessor macros.
5. `accepts_mean`: what "equal" means for floating point. Think about which margin fits which scale.

`mutants.hpp` holds what your checkers in 2, 3 and 5 face: spoilers. Optional: add a `my_tests.cpp` with your
own `TEST_CASE`s. For reports, learn the *golden test*: compare output with a checked-in expected file,
after masking what changes between runs.

## Run
From `02-tools/lessons`:
```sh
cmake --preset debug && cmake --build --preset debug --target lesson01 && ctest --preset debug -L L01
```

## Check yourself
1. Why is `-1 < v.size()` false?
2. Two `SECTION`s follow some setup code. How many times does the setup run?
3. Your test still passes with the bug put back. What does that say about the test?
