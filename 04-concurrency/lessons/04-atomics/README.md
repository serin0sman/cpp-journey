# 04. Atomics
Book: A Tour of C++ (3rd ed) §18.3.2; cppreference "std::memory_order" · Builds on: L01, L02, 03-machine L01 (cache lines), 01-core L10 (templates) · Prepares: stages 9 and 10 (benchmarks, ring buffer)

## Coming from other languages
- `std::atomic<T>` makes **one** operation indivisible. `a = a + 1` is a load then a store:
  two operations, updates get lost. `a.fetch_add(1)` (or `++a`) is one.
- `volatile` is not for threads. It neither makes things atomic nor orders them.
- Atomicity and **ordering** are separate. The default, `seq_cst`, is the safest.
  `relaxed` is atomic but says nothing about other memory.
- A `release` store and the `acquire` load that reads it form a pair: everything written
  before the store is visible after the load. Without the pair, touching that other data
  is a data race even if the flag "arrived".
- `compare_exchange_weak` may fail even when the values match (so it lives in a loop), and
  each failure hands you the value it found: **re-check your condition** before retrying.
- Memory that is **reused** needs ordering in both directions: the writer must know the
  reader has finished, just as the reader must know the writer has.
- **False sharing**: two unrelated variables on one cache line make two cores fight over it.
  Correct, just slow. TSan does not report it; `perf` shows the extra cache misses (03-machine L02).
- TSan does understand orderings: one too weak to protect plain (non-atomic) data shows up as a
  race when the run exercises it. A wrong order among atomics alone is not reported.

## Syntax you need
```cpp
std::atomic<int> dial{1};
dial.store(5);
int now = dial.load();
dial.fetch_sub(2);                                  // returns the value before
int seen = dial.load();
while (!dial.compare_exchange_weak(seen, seen * 2)) // fails: seen is refreshed
    ;

flag.store(true, std::memory_order_release);
bool ready = flag.load(std::memory_order_acquire);

std::atomic_flag used;                              // always lock-free (atomic<T> need not be)
bool was_used = used.test_and_set();                // sets it, returns the old value
used.clear();                                       // both take a memory order

struct alignas(64) Tile { int weight; };            // alignas works on members too
offsetof(Tile, weight)                              // byte offset, <cstddef>
```

## Exercises
Add members in `exercises.hpp`; no `std::mutex` in this lesson.
1. `Meter`: count, sum and maximum of samples. (`fetch_add`, `compare_exchange_weak`)
2. `Turnstile`: let at most `limit` callers in, ever. (compare-exchange loop)
3. `Published<T>`: one thread publishes a value, others read it. (release / acquire)
4. `SpinLock`: usable with `std::lock_guard`. (`std::atomic_flag`, orders; uses L02)
5. `Baton`: two threads take turns at plain data. Write a comment saying, for **each**
   direction, which store pairs with which load. (release / acquire)
6. `LinkStats`: lay out a struct so threads do not share cache lines. (`alignas`)

## Run
From `04-concurrency/lessons`. **Always run the tsan line too**: on x86 a wrong order often
passes the debug run.

    cmake --preset debug && cmake --build --preset debug --target lesson04 && ctest --preset debug -L L04
    cmake --preset tsan  && cmake --build --preset tsan  --target lesson04 && ctest --preset tsan  -L L04

## Check yourself
1. Two threads each run `if (a.load() < 10) a.fetch_add(1);`. What can `a` end up as?
2. What exactly does an acquire load promise, and only when?
3. Another writer raises the peak while you are retrying: what must your loop do?
