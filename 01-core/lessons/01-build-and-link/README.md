# 01. Build and link
Book: A Tour of C++ (3rd ed) §1.2, §1.3, §3.2, §3.3 · Builds on: nothing · Prepares: capstone stages 0 and 9, and the build/test loop of all of them

## Coming from other languages
- No interpreter. The compiler turns **each `.cpp` alone** into an object file, then the linker joins them.
  Saving a file changes nothing until you build again, and `ctest` does not build.
- A name must be declared *above* the line that uses it.
- `#include` pastes the file's text; it is not an import. `#pragma once` stops a double paste.
- `using namespace x;` pulls in every name from `x`. Never write it in a header.
- Declaration = signature + `;`. Definition = signature + body. Declare as often as you like, define
  **exactly once** in the program. `inline` functions are one exception: they may be defined in a header.

## Syntax you need
```cpp
// zoo.hpp
#pragma once
namespace zoo { int legs(int animals); }              // declaration
namespace zoo::aquarium { int fins(int fish); }       // nested namespace

// zoo.cpp
#include "zoo.hpp"                                    // "..." your files, <...> the library
int zoo::legs(int animals) { return animals * 4; }    // definition
namespace { int visitors = 0; }                       // unnamed namespace: private to this .cpp
```

## Run (do this before writing any code)
From `01-core/lessons`:
```sh
cmake --preset debug                             # once; first time downloads Catch2
cmake --build --preset debug --target lesson01
ctest --preset debug -L L01                      # 4 tests, all failing with "TODO"
./build/debug/lesson01 "[ex1]"                   # one exercise's test, run directly
```
A failure shows the test's `file:line`, the `CHECK` that failed, then the reason.
Other presets: `asan` (memory and undefined-behaviour checks), `release` (optimised), `tsan` (threads, later).
Add `-v` to the build command to see the real compiler calls. For editor completion, open
`01-core/lessons` after the first `cmake --preset debug`.

## Break it on purpose
Do each, build, read the output, undo. Ignore the very long command line after `FAILED:`.

**A. Compile error.** Add the line `secnds = 1;` at the top of `seconds_in`:
```
.../exercises.cpp:LINE:COL: error: ‘secnds’ was not declared in this scope; did you mean ‘seconds’?
```
One file failed to compile. Always fix the *first* error first; later ones are often fallout.

**B. Linker error, no definition.** Delete the whole `shop::line_total` function from `exercises.cpp`
(leave the header alone):
```
/usr/bin/ld: .../tests.cpp.o: in function `CATCH2_INTERNAL_TEST_4()':
.../tests.cpp:19: undefined reference to `shop::line_total(int, int)'
collect2: error: ld returned 1 exit status
```
Every file compiled, because the declaration satisfied the compiler. The *linker* found no body.
The line shown is a caller, not the place where the body belongs.

**C. Linker error, two definitions.** Remove the word `inline` from `square` in `exercises.hpp`:
```
.../exercises.hpp:15: multiple definition of `square(int)'; ... first defined here
```
The header was pasted into `exercises.cpp` and `tests.cpp`, so both object files got a `square`.

## Exercises (look for `YOUR TASK`)
**Write your code in `exercises.cpp` (exercise 2 goes in `exercises.hpp`).** Each thing to write has a `YOUR TASK` comment above it
saying what to do. Go top to bottom. The whole lesson must compile before any test runs.
To run one exercise's tests after building: `./build/debug/lesson01 "[ex1]"`.

1. `seconds_in`: define a function that is declared elsewhere.
2. `square`: a definition that lives in a header.
3. `shop::line_total` and `shop::bulk::line_total`: one name, two namespaces. The bulk one should reuse
   the plain one. Inside `shop::bulk`, which `line_total` does an unqualified call find?
4. `tally::add` and `tally::total`: state that outlives a call and is visible only in `exercises.cpp`.

## Check yourself
1. A build fails with `undefined reference`. Did the compiler or the linker report it, and what is missing?
2. Why can a header hold `inline int f() {...}` but not `int f() {...}`?
3. What does a `.cpp` file know about functions defined in another `.cpp` file?
