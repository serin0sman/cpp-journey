# 04 · Concurrency lessons

Do these in order, then build the capstone following [STAGES.md](../docs/STAGES.md).

- [01. Threads](01-threads/README.md)
- [02. Locks and condition variables](02-locks-and-condition-variables/README.md)
- [03. Futures and callables](03-futures-and-callables/README.md)
- [04. Atomics](04-atomics/README.md)
- [05. Cancellation and determinism](05-cancellation-and-determinism/README.md)

Each lesson has a `README.md` to read, exercises to write or fix, and `tests.cpp` to check them. The tests fail until you do.

Run from this folder, replacing `01` with the lesson number:

```sh
cmake --preset debug
cmake --build --preset debug --target lesson01
ctest --preset debug -L L01
```

Other presets: `release`, `asan`, `tsan`.
