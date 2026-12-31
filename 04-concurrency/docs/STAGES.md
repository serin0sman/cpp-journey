# workpool in stages

Do the lessons in [`../lessons/`](../lessons/) first. All commands run from `04-concurrency/`.
"L01" means lesson 01 of this module.

**Build once before every test command:** `cmake --preset debug && cmake --build --preset debug`

## Stage 0: get a build (do this first)
The test program links only when **every** declared operation has a definition, so as
shipped not even one test can run. Give each operation a placeholder body of your own that
throws, then replace the placeholders stage by stage. The shape (toy names):

```cpp
template <class T>
void Kettle<T>::boil() { throw std::logic_error("TODO"); }   // templates: in the header
```
- Queue: constructor, `push`, `try_push`, `pop`, `try_pop`, `close`, `closed`, `size`, `capacity`.
- Pool: constructor, destructor, `submit`, `shutdown`, `worker_count`. The destructor's
  placeholder stays **empty**: a destructor must not throw.
- Leave parameters unnamed until you use them, to keep the warnings quiet.
- Non-template members defined outside the class in a header need `inline`.

Revisit: 01-core L01 (declaration vs definition), L10 (templates). Files: `include/workpool/*.hpp`.
**Done when** the build succeeds. Every test failing or aborting is expected here.

Only the current and earlier stages need to pass. While a later operation is still a
placeholder, running the whole suite can abort or time out; use the `-R` filters below.

## Stage 1: queue storage without blocking
Goal: constructor checks, FIFO order, `size`, `capacity`, `try_push`, `try_pop`, and the
simple path of `push` / `pop`. Revisit: L02, 01-core L07-L10. File: `bounded_queue.hpp`.

    ctest --preset debug -R "BoundedQueue (rejects capacity 0|is FIFO|try_push honors)"

**Done when** those 3 tests pass.

## Stage 2: close and drain
Goal: `close`, `closed`, and what every operation does afterwards. Revisit: L02. Same file.

    ctest --preset debug -R "BoundedQueue close is idempotent"

**Done when** it passes and stage 1 still does.

## Stage 3: blocking and waking
Goal: `push` waits while full, `pop` waits while empty, `close` wakes both. Revisit: L02.

    ctest --preset debug -R "BoundedQueue (push blocks|pop blocks|close wakes)"

**Done when** those 4 tests pass.

**When a test hangs** (this stage or any later one) it fails with a `HANG:` message. To see
where each thread is stuck (the hang guard is off under a debugger):

    gdb --args build/debug/workpool_tests "BoundedQueue survives multi-producer multi-consumer stress"

Type `run`, press Ctrl-C once it sits still, then `thread apply all bt`.

## Stage 4: move-only values and stress
Goal: no copies of `T` anywhere; many producers and consumers. Revisit: 01-core L09, L02.

    ctest --preset debug -R "BoundedQueue (supports move-only|survives)"
    ctest --preset debug -R "^BoundedQueue"

**Done when** all 10 queue tests pass. Record your choices in `decisions.md`.

## Stage 5: a pool that runs a task
Goal: construction, workers, `worker_count`, `submit` with a result, and a destructor that
joins (you need it from the start). Revisit: L01, L03. File: `thread_pool.hpp`.

    ctest --preset debug -R "ThreadPool (rejects zero|reports worker_count)"

**Done when** those 2 tests pass.

## Stage 6: any task
Goal: move-only callables and arguments, exceptions through the future, many tasks.
Revisit: L03 (forwarding, `packaged_task`, `Chores`: keeping a call for later), L01.

    ctest --preset debug -R "ThreadPool (supports move-only|propagates|completes many)"

**Done when** those 3 tests pass.

## Stage 7: shutdown
Goal: `shutdown` drains, is repeatable and refuses new work; the destructor drains; workers
really run in parallel. Revisit: L01, L02, 01-core L08.

    ctest --preset debug -R "ThreadPool (shutdown|destructor|runs tasks)"

**Done when** those 3 tests pass. Write the shutdown order into `decisions.md`.

## Stage 8: prove it
Goal: the whole suite in all four presets, repeatedly. Revisit: 02-tools L02.

    ctest --preset debug --repeat until-fail:100
    cmake --preset release && cmake --build --preset release && ctest --preset release
    cmake --preset asan    && cmake --build --preset asan    && ctest --preset asan
    cmake --preset tsan    && cmake --build --preset tsan    && ctest --preset tsan

**Done when** all are green with zero warnings.

## Stages 9-11: your own design
No tests are provided, so you write them (02-tools L01) and add them to `CMakeLists.txt`.
Begin each test name with its stage, e.g. `TEST_CASE("S10 ring is FIFO")`, then select one
stage with `ctest --preset debug -R "^S10 "`. The assignment PDF has the full requirements.

| Stage | Goal | Revisit | Files | Done when |
|---|---|---|---|---|
| 9 | Benchmarks: submit overhead, thread scaling, false sharing | 03-machine L02, 02-tools L06, L04 | `benchmarks/` | repeatable tables with median and spread, explained with `perf` |
| 10 | `SpscRingBuffer<T>` | L04, L02 | a new header in `include/workpool/`, `tests/` | ordering argued in writing, 10M-item stress TSan-clean, compared with the queue |
| 11 | `parfarm` | L05, L03, 03-machine L01 | `include/workpool/`, `src/`, `tests/` | same seed gives the same results at any thread count; cancellation, pinning, scaling table |

Notes for these stages:
- **9:** to show false sharing, compare `perf stat` cache-miss counts padded and unpadded;
  `perf c2c` (man perf-c2c) points at the lines that bounce between cores, but needs more
  privileges: on this machine `perf c2c record` fails as a normal user.
- **10:** for a capacity of 2^k and an unsigned `index`, `index & (capacity - 1)` equals
  `index % capacity`. Decide how you tell a full ring from an empty one, and write the
  ordering argument for both directions (L04, `Baton`).
- **11:** in `lscpu -e`, the last number in the `L1d:L1i:L2:L3` column is the L3 cache; on
  this CPU, the CPU numbers that share it are on the same CCD. A reduction on your pool
  combines the values its futures return. Compare with the 16-process baseline using the
  same total work: same job count, same job size.
- **11, OpenMP:** GCC's OpenMP runtime is invisible to TSan, which then reports false races,
  so keep that part out of the TSan build.
