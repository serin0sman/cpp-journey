# MACHINE — `minigemm`

*Capstone: single-threaded, cache-blocked, SIMD matrix multiply with a roofline story · scaffold level 3 (oracle + benchmark harness) · status: **not started***

**Sequence:** Module 03 of 06 — assumes modules 01–03 (CORE → TOOLS → MACHINE) · **Scaffold:** Level 3 (oracle).

**Assignment sheet:** [docs/assignment.pdf](docs/assignment.pdf) · **Scaffold guide:** [docs/SCAFFOLD.md](docs/SCAFFOLD.md)

> **Driving question:** How close to this machine's peak GFLOP/s can I push my own matrix multiply, and can I account for every remaining factor with a roofline, benchmarks, and the generated assembly?

## Step 1: lessons, Step 2: capstone

1. Work through [`lessons/`](lessons/) 01-06 (memory, measurement, compiler, SIMD, blocking and
   roofline, register blocking and packing).
2. Then build `minigemm` in the order of [`docs/STAGES.md`](docs/STAGES.md).

## Scope

- Correct `C = A*B` for `float`/`double` across edge sizes (0, 1, odd, non-square, large)
- Naive → cache-blocked (+ panel packing) → register-blocked SIMD microkernel (AVX-512 + scalar fallback)
- Benchmark suite with warmup/repetitions, median and spread, `perf` counters; roofline; assembly inspection; single-thread OpenBLAS/Eigen comparison
- Optional extension after Module 04 (CONCURRENCY): multi-threaded variants and 1–16 thread scaling

## What is scaffolded (Level 3 — oracle)

No API or kernel skeleton. The scaffold gives you the measuring instruments and the
acceptance thresholds; you design the library, kernels, dispatch and tests.

| Path | What it is |
|---|---|
| `oracle/` | Reference `float`/`double` GEMM plus the deterministic tolerance checker |
| `harness/` | `minigemm_oracle_check` and `minigemm_bench` CLIs, config/JSON/stats support, `thresholds.json` |
| `adapter/adapter.hpp` | Minimal integration contract: buffer layout, `C` semantics, variant table, `not_implemented` |
| `adapter/student_adapter.cpp` | **Your entry point**: wire your `naive`, `blocked` and `simd` stages into the variant table |
| `adapter/oracle_adapter.cpp` | Provided oracle-backed variant for harness self-tests |
| `docs/SCAFFOLD.md` | Contract, modes, tolerances, thresholds, commands and workflow |
| `CMakeLists.txt`, `CMakePresets.json` | `debug` / `release` / `asan` / `tsan` presets and CTest registration |

`include/minigemm/`, `src/`, `tests/` and `benchmarks/` are yours. `src/**/*.cpp` is compiled
into the `minigemm_student` target automatically, and `include/` is on the include path.

## Build, check, measure

```sh
cd 03-machine
cmake --preset debug
cmake --build --preset debug

ctest --preset debug -L scaffold --output-on-failure   # scaffold health: 3 pass
ctest --preset debug --output-on-failure               # 1 failure = student_correctness (pending your adapter)

./build/debug/minigemm_oracle_check --candidate oracle # oracle self-check
./build/debug/minigemm_bench --candidate oracle --precision float --sizes 128
```

Student acceptance (benchmark in **Release**, pinned):

```sh
cmake --preset release && cmake --build --preset release
ctest --preset release -L acceptance --output-on-failure   # correctness only, not speed
./build/release/minigemm_oracle_check --candidate student
./build/release/minigemm_bench --candidate student --json build/release/bench.json

# both precisions, all three stages:
./build/release/minigemm_bench --candidate student --precision both --json build/release/bench-both.json
```

Until `adapter/student_adapter.cpp` is implemented, both student commands exit non-zero with a
clear PENDING message. While you climb the ladder, the checker can pass before the benchmark:
it checks the variants you expose, while the benchmark acceptance requires all three labels
`naive`, `blocked`, `simd`. The acceptance floors are calibrated for the reference machine
(Ryzen 9 7950X3D, ~180 GFLOP/s single-core `float` peak); see
[docs/SCAFFOLD.md](docs/SCAFFOLD.md) for the threshold table, how to recalibrate for other
hardware, profiling modes (`--variant`, `--no-gate`), `perf stat` usage and the full workflow.

## Done when

- The oracle passes for both precisions across edge sizes (0, 1, odd, non-square, 512+) within the configured tolerance; `ctest --preset release -L acceptance` is green.
- `naive`, `blocked` and `simd` exist and are exposed through the adapter; `minigemm_bench --candidate student` passes the acceptance thresholds in Release on a pinned core.
- The scalar fallback builds and passes the same oracle without AVX-512; no illegal instruction on a non-AVX-512 machine.
- Reproducible GFLOP/s table with median/spread and `perf` counters; roofline table; assembly notes; single-thread OpenBLAS/Eigen comparison; README with reproduction commands.
- (Optional extension after Module 04: threaded variants and 1–16 thread scaling, measured separately.)
