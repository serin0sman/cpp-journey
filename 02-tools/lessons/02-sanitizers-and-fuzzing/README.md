# 02. Sanitizers and fuzzing
Book: A Tour of C++ (3rd ed) §6.3, §15.2 (the tools are not in the book: see cppreference "Undefined behavior" and the LLVM libFuzzer documentation) · Builds on: core L03, L08, L09 and L01 · Prepares: the config-parser fuzz target, "sanitizers clean"

## Coming from other languages
- *Undefined behaviour* is not an error you get. The program may work, print nonsense or crash elsewhere.
- Nothing checks bounds or lifetimes for you: a pointer, reference or view can outlive what it points at.
- `int * int` is computed in `int`, even if the result goes into a 64-bit variable.
- Memory from `new` stays allocated until `delete`, on every path.

## Reading a report
| Report says | Meaning | Look at |
|---|---|---|
| `heap-buffer-overflow` | read or write past an allocation | first stack = the access |
| `heap-use-after-free` | used after it was freed | three stacks: use, free, allocation |
| `runtime error: signed integer overflow` | UBSan: arithmetic left the range | the file:line given |
| `detected memory leaks` (at exit) | allocated, never freed | where it was allocated |

At `-O0` g++ 16 also checks some indexing itself: `Assertion '__n < this->size()' failed`; use `bt` in gdb.
`UBSAN_OPTIONS=print_stacktrace=1` adds a stack to UBSan reports. Leak detection cannot run under a debugger.

## Syntax you need
```cpp
std::span<const std::uint8_t> view(ptr, n);   // <span>: a pointer and a length, owns nothing
view.size();  view.empty();  view[0];  view.data();  view.subspan(1, 4);
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size);
```
A fuzz target needs clang. In a CMake project, guard it:
```cmake
if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
  add_executable(fuzz_zoo fuzz/fuzz_zoo.cpp)          # no main(): libFuzzer has one
  target_compile_options(fuzz_zoo PRIVATE -fsanitize=fuzzer,address,undefined -fno-sanitize-recover=all -g)
  target_link_options(fuzz_zoo PRIVATE -fsanitize=fuzzer,address,undefined)
  target_link_libraries(fuzz_zoo PRIVATE zoo_core)    # build zoo_core instrumented too (below)
endif()
```
`zoo_core` needs `-fsanitize=fuzzer-no-link,address,undefined -fno-sanitize-recover=all` as well:
without `fuzzer-no-link` the fuzzer cannot see which branches its inputs reach, and without
`-fno-sanitize-recover` UBSan only prints and the run carries on.

## Exercises
Fix the cause, not the symptom. This lesson is always built with the sanitizers on.

1. `sum_last`: an out-of-bounds read; watch the unsigned subtraction too.
2. `file_suffix`, `duplicate_first`: two dangling references (core L03, L04).
3. `SampleLog`: a leak and a shallow copy; the rule of zero (core L08, L09).
4. `total_bytes`: signed overflow (core L02).
5. `LLVMFuzzerTestOneInput` in `fuzz_target.cpp`.
6. `decode_frame` in `frame.cpp`. Fuzz, fix, fuzz again until it survives 30 seconds.

For 5 and 6, from this folder:
```sh
clang++ -std=c++20 -g -O1 -fsanitize=fuzzer,address,undefined -fno-sanitize-recover=all fuzz_target.cpp frame.cpp -o /tmp/fuzz_frame
/tmp/fuzz_frame -max_total_time=30 -artifact_prefix=/tmp/        # a crash leaves its input in /tmp
/tmp/fuzz_frame /tmp/crash-<hash>                                # replays that one input
```

## Run
From `02-tools/lessons`:
```sh
cmake --preset debug && cmake --build --preset debug --target lesson02 && ctest --preset debug -L L02
```

## Check yourself
1. Why can a use-after-free pass a thousand test runs without sanitizers?
2. What can a fuzzer find that your hand-written tests probably will not, and what can it not judge?
3. `std::string_view v = make_name();` where `make_name` returns `std::string`. What is wrong?
