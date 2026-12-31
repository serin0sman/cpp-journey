# 02. Benchmarking and perf

**Book:** read *A Tour of C++* (3rd ed.) §16.2 first. The lesson adds what you need beyond it.

Book: A Tour of C++ (3rd ed) §16.2 (the rest: `man perf-stat`) · Builds on: 02-tools L06, 01-core L11, L13 · Prepares: every measurement in the capstone

## Coming from other languages
- A `Debug` build (`-O0`) can be many times slower than `Release`, and **not evenly**.
  Never compare or publish Debug timings.
- The optimiser **deletes work whose result nobody uses**. A benchmark must use what it
  computes (return it, sum it, print it) or it may time an empty loop.
- Using the result is necessary, **not sufficient**. With inputs known at compile time it can
  compute the answer in advance, or compute it once and reuse it for every repetition. Take
  inputs from run time, and after L03 check that the timed loop still does the work.
- One run is noise. Warm up, repeat, report the median and the spread.
- `steady_clock` never jumps; `system_clock` can.

## Syntax you need
```cpp
const auto start = std::chrono::steady_clock::now();          // <chrono>
const std::chrono::duration<double> took = std::chrono::steady_clock::now() - start;
double seconds = took.count();

std::chrono::nanoseconds budget{1500};                        // integer nanoseconds
auto in_us = std::chrono::duration<double, std::micro>(budget);   // 1.5

template <class Timer = RealTimer, class Job> void run(Job&& job);  // call as run<FakeTimer>(job)
auto now = Timer::now();                                      // any clock type has a static now()

volatile int unknown = 1000;                                  // must really be read at run time
const int count = unknown;                                    // so count is not a constant

std::map<std::string, int, std::less<>> ages;                 // lookup by string_view works
```
perf: `perf stat -x, -o counters.csv -e cycles,instructions -- ./program`

## Exercises (all in `exercises.hpp`)
1. `summarize`: min, median, max and `spread = (max - min) / median` (0 if the median is 0).
   An even count takes the mean of the two middle values; empty throws `std::invalid_argument`.
2. `rate_per_second`: operations per second from a `std::chrono::nanoseconds`; 0 if no time passed.
3. `measure<Clock>`: call `work()` `warmup` times untimed, then `repetitions` times, timing each
   call with `Clock`. `checksum` is the sum of what the **timed** calls returned (so the
   results are used). The test passes a fake clock.
4. `parse_perf_csv`: the text `perf stat -x,` writes, as `event -> value`. Fields are
   `value,unit,event,...`. Skip blank and `#` lines. Drop a `:u` / `:k` suffix from the event.
   `<not counted>` / `<not supported>` become an empty optional. Fewer than 3 fields or any
   other non-number throws `std::runtime_error` (uses 01-core L13 `std::from_chars`).
5. `instructions_per_cycle`: empty if either counter is missing or empty, or cycles is 0.

## Run
From `03-machine/lessons`:
```sh
cmake --preset debug && cmake --build --preset debug --target lesson02 && ctest --preset debug -L L02
```

## Look at real counters (no code to write)
From `03-machine`, after a release build of the capstone scaffold (`cmake --preset release &&
cmake --build --preset release`):
```sh
perf stat -e cycles,instructions,L1-dcache-loads,L1-dcache-load-misses -- \
  ./build/release/minigemm_bench --candidate oracle --no-gate --precision float --sizes 512 --warmup 0 --reps 1
```
IPC = instructions / cycles. L1 miss ratio = L1-dcache-load-misses / L1-dcache-loads.
The oracle is a plain triple loop. `perf` counts the **whole process**: start-up, filling the
inputs and the checksum, not only the multiply. Try `--sizes 64`: the elapsed time `perf`
reports dwarfs the `ms` the harness timed. Then add `--reps 200` and see how the ratios move.

## Check yourself
1. Why the median rather than the mean or the minimum?
2. What could the optimiser do to a timed loop whose result is thrown away?
3. Which of IPC and miss ratio tells you more about *why* a loop is slow?
