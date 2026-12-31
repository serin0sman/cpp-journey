# 03 · Machine lessons

Do these in order, then build the capstone following [STAGES.md](../docs/STAGES.md).

- [01. Memory and layout](01-memory-and-layout/README.md)
- [02. Benchmarking and perf](02-benchmarking-and-perf/README.md)
- [03. Compiler and assembly](03-compiler-and-assembly/README.md)
- [04. SIMD intrinsics](04-simd-intrinsics/README.md)
- [05. Blocking and the roofline](05-blocking-and-roofline/README.md)
- [06. Register blocking and packing](06-register-blocking-and-packing/README.md)

Each lesson has a `README.md` to read, exercises to write or fix, and `tests.cpp` to check them. The tests fail until you do.

Run from this folder, replacing `01` with the lesson number:

```sh
cmake --preset debug
cmake --build --preset debug --target lesson01
ctest --preset debug -L L01
```

Other presets: `release`, `asan`, `tsan`.
