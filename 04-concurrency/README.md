# workpool — Concurrency capstone, Level 1 (guided scaffold)

*C++ skill tree · CONCURRENCY module capstone · scaffold level 1 of 4*

**Sequence:** Module 04 of 06 — assumes modules 01–04; current entry point (guided scaffold).

**Assignment sheet:** [docs/assignment.pdf](docs/assignment.pdf) · **Skills index:** [../docs/skills-index.pdf](../docs/skills-index.pdf)

> **Driving question:** Can I run many independent jobs in one process across all cores with deterministic results and clean shutdown — correct under TSan and stress, and scaling near-linearly?

This repo is the first level of the scaffold ladder. Like a university assignment, you get the skeleton, behavior comments, build presets, and a **failing acceptance test suite** (your autograder). You write the implementation. Later capstones get less scaffolding and more design freedom.

## What is already here

| Path | What it is |
|---|---|
| `include/workpool/bounded_queue.hpp` | `BoundedQueue<T>` API + behavior contract + `TODO` stubs that throw |
| `include/workpool/thread_pool.hpp` | `ThreadPool` API + behavior contract + `TODO` stubs that throw |
| `tests/test_bounded_queue.cpp` | The spec for the queue: FIFO, blocking, close, move-only, MPMC stress |
| `tests/test_thread_pool.cpp` | The spec for the pool: futures, exceptions, move-only, shutdown, drain, parallelism |
| `CMakeLists.txt`, `CMakePresets.json` | `debug`, `release`, `asan` (ASan+UBSan), `tsan` presets |
| `docs/decisions.md` | Prompt sheet you fill in as you make design choices |

Running the tests right now should fail: every stub throws `std::logic_error("TODO: ...")`. That's the intended starting state.

## What you implement

1. **`BoundedQueue<T>`** — a fixed-capacity, thread-safe queue. The exact contract is in the header and encoded in the tests.
2. **`ThreadPool`** — fixed workers, `submit` returning `std::future`, exception propagation, move-only tasks, graceful `shutdown()`, draining destructor.

Everything is header-only right now. You may keep it that way or add a `.cpp`; either is fine. Do **not** change the tests without recording why in `docs/decisions.md` — the tests are the win condition.

## Build and test

First configure downloads Catch2 (a few MB, needs network once):

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug --output-on-failure
```

Other presets:

```sh
cmake --preset asan   && cmake --build --preset asan   && ctest --preset asan   --output-on-failure
cmake --preset tsan   && cmake --build --preset tsan   && ctest --preset tsan   --output-on-failure
cmake --preset release && cmake --build --preset release && ctest --preset release --output-on-failure
```

Each Catch2 test case is a separate CTest test with a 120 s timeout. A deadlock is a bug: CTest will kill the test and report the timeout.

## Rules of the assignment

1. **Write the implementation yourself.** Use docs and references for API knowledge, not full solutions. Once tests pass, use an assistant as a reviewer — not as the author.
2. **Read the failing test first**, then the header contract. The tests are the exact spec.
3. Get one test green at a time. Re-run the suite after every change.
4. No sleeps to "fix" races, no skipped tests, no `-Wno-*` to silence warnings.
5. Fill in `docs/decisions.md` as you go — especially the queue's close semantics and the pool's shutdown order.
6. If it passes in debug but fails in `release`, or only fails sometimes, it's a bug, not luck.

### Hints (not solutions)

- Queue: decide what state the mutex protects; which predicate each blocked waiter checks; why a `while` loop around a condition-variable wait is required; what `close()` must wake.
- Pool: the task representation must hold move-only callables (think `std::move_only_function` or a wrapped `std::packaged_task`); decide what `shutdown()` does before joining; think about destruction order of members and about a worker seeing a closed queue.
- The barrier test will hang if tasks never run concurrently — that is intentional.

## Definition of done (Level 1)

- [ ] All tests pass in `debug`
- [ ] All tests pass in `release`
- [ ] All tests pass in `asan` (ASan + UBSan, leak-checked)
- [ ] All tests pass in `tsan` (ThreadSanitizer)
- [ ] Zero compiler warnings
- [ ] `docs/decisions.md` filled in for queue and pool
- [ ] You can explain, without notes: close-wakeup semantics, spurious wakeups, move-only task handling, and shutdown/destructor ordering

## Not scaffolded (you design these later)

- **Week 3:** benchmarks (`submit` overhead vs task size, throughput vs thread count, false sharing).
- **Week 4:** lock-free `SpscRingBuffer<T>`.
- **Weeks 5–6:** `parfarm` — N independent jobs, deterministic seeding, cancellation, pinning, scaling report.

Those are deliberately left blank: fading the scaffold is the point.
