# 05 · Domain lessons

Do these in order, then build the capstone following [STAGES.md](../docs/STAGES.md).

- [01. Floating point](01-floating-point/README.md)
- [02. ODE integrators](02-ode-integrators/README.md)
- [03. Data and reproducibility](03-data-and-reproducibility/README.md)
- [04. OpenMP](04-openmp/README.md)

Each lesson has a `README.md` to read, exercises to write or fix, and `tests.cpp` to check them. The tests fail until you do.

Run from this folder, replacing `01` with the lesson number:

```sh
cmake --preset debug
cmake --build --preset debug --target lesson01
ctest --preset debug -L L01
```

Other presets: `release`, `asan`, `tsan`.
