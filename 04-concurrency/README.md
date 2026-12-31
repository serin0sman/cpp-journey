# workpool — Concurrency capstone, Level 4 (contract + acceptance tests)

*C++ skill tree · CONCURRENCY module capstone · scaffold level 4 of 5 — contract + acceptance tests*

**Sequence:** Module 04 of 06 — assumes modules 01–04.

**Assignment sheet:** [docs/assignment.pdf](docs/assignment.pdf)

> **Driving question:** Can I run many independent jobs in one process across all cores with deterministic results and clean shutdown — correct under TSan and stress, and scaling near-linearly?

## Step 1: lessons, Step 2: capstone

1. **Learn:** the five lessons in [`lessons/`](lessons/), in order (threads, locks, futures, atomics, cancellation).
2. **Build:** the capstone, stage by stage, following [`docs/STAGES.md`](docs/STAGES.md). It explains how to get one stage green at a time.

This repo is Level 4 of the five-level scaffold ladder. This is a contract-level assignment: you get the **public API declarations and behavior contracts**, the **acceptance tests** (your autograder), build presets and design-decision prompts. You get **no implementation**: the headers contain no stub bodies and no private state. You design the private representation and write every declared operation. The later phases (benchmarks, ring buffer, `parfarm`) are unscaffolded too.

The ladder fades along the cumulative module order: level 1 guided → `01-core`, level 2 spec'd → `02-tools`, level 3 oracle → `03-machine`, **level 4 contract → this module**, level 5 free → `05-domain`, `06-side`.

## What is already here

| Path | What it is |
|---|---|
| `include/workpool/bounded_queue.hpp` | `BoundedQueue<T>` public API + behavior contract (declarations only, no stubs) |
| `include/workpool/thread_pool.hpp` | `ThreadPool` public API + behavior contract (declarations only, no stubs) |
| `tests/test_bounded_queue.cpp` | The spec for the queue: FIFO, blocking, close, move-only, MPMC stress |
| `tests/test_thread_pool.cpp` | The spec for the pool: futures, exceptions, move-only, shutdown, drain, parallelism |
| `CMakeLists.txt`, `CMakePresets.json` | `debug`, `release`, `asan` (ASan+UBSan), `tsan` presets |
| `docs/decisions.md` | Prompt sheet you fill in as you make design choices |

**Initial state:** the test target does not build yet. The headers declare the operations without defining them, so the build fails with missing-definition errors (a `submit` instantiation that is used but never defined, and undefined references to the `BoundedQueue<T>` operations). That is intended: the suite compiles and runs once you implement every declared operation.

## What you implement

1. **`BoundedQueue<T>`** — a fixed-capacity, thread-safe queue. The exact contract is in the header and encoded in the tests.
2. **`ThreadPool`** — fixed workers, `submit` returning `std::future`, exception propagation, move-only tasks, graceful `shutdown()`, draining destructor.

The public API is header-only and the templates must be defined where the tests can see them: keep their definitions in `include/workpool/`, or split them into an included `.ipp`; you may also add a `.cpp` (and wire it into `CMakeLists.txt`). Do **not** change the tests without recording why in `docs/decisions.md` — the tests are the win condition.

## Build and test

First configure downloads Catch2 (a few MB, needs network once):

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug --output-on-failure
```

The configure step works as-is; the build fails with missing-definition errors until you implement the declared operations.

Other presets:

```sh
cmake --preset asan   && cmake --build --preset asan   && ctest --preset asan   --output-on-failure
cmake --preset tsan   && cmake --build --preset tsan   && ctest --preset tsan   --output-on-failure
cmake --preset release && cmake --build --preset release && ctest --preset release --output-on-failure
```

Each Catch2 test case is a separate CTest test. A deadlock is a bug: a test that hangs ends itself after 15 s (30 s for the stress test) with a `HANG:` message saying where to look. That guard (in `tests/test_support.hpp`) is off under gdb, so you can inspect the stuck threads; CTest's 120 s timeout stays as a backstop.

## Rules of the assignment

1. **Write the implementation yourself.** Use docs and references for API knowledge, not full solutions. Once tests pass, use an assistant as a reviewer — not as the author.
2. **Read the tests first, then the header contract.** The tests are the exact spec.
3. Get one test green at a time. Re-run the suite after every change.
4. No sleeps to "fix" races, no skipped tests, no `-Wno-*` to silence warnings.
5. Fill in `docs/decisions.md` as you go — especially the queue's close semantics and the pool's shutdown order.
6. If it passes in debug but fails in `release`, or only fails sometimes, it's a bug, not luck.

## Definition of done (Level 4)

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
