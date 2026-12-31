# minigemm in stages

Do the lessons first. All commands run from `03-machine/`. Configure once per preset
(`cmake --preset debug`, `cmake --preset release`). Time only in `release`.
The variant labels `naive`, `blocked`, `simd` and the files under `adapter/` (except your
`student_adapter.cpp`), `oracle/` and `harness/` are fixed by the scaffold; the design behind
them is yours.

`CHECK` below means: `cmake --build --preset debug && ctest --preset debug -L acceptance`
(the oracle check of every variant your adapter exposes; it does **not** check speed).

## 0. Know the instruments
- Lessons: L02. Read `docs/SCAFFOLD.md` and `adapter/adapter.hpp`.
- Run: `cmake --build --preset debug && ctest --preset debug -L scaffold`
- Done when: the three scaffold tests pass, and `-L acceptance` fails with `Verdict: PENDING`.

## 1. Naive, correct in both precisions
- Lessons: L01; 01-core L10; 02-tools L01 (the oracle compares with `atol` and `rtol`, never `==`).
  Files: `include/minigemm/`, `src/`, `adapter/student_adapter.cpp`.
- Run: `CHECK`
- Traps: `k == 0` with `m, n > 0` must still write zeros. The adapter passes `int`: convert to
  `std::size_t` **before** multiplying sizes.
- Done when: `naive` passes every case in `float` and `double`, including the zero sizes.

## 2. Baseline
- Lessons: L02. Files: `benchmarks/` (your notes and JSON).
- Run: `cmake --build --preset release && ./build/release/minigemm_bench --candidate student --variant naive --precision both`
  then `perf stat -e cycles,instructions,L1-dcache-loads,L1-dcache-load-misses -- ./build/release/minigemm_bench --candidate student --variant naive --no-gate --sizes 512 --warmup 0 --reps 1`
- Done when: GFLOP/s, spread, IPC and L1 miss ratio are written down with machine, core and compiler.

## 3. Cache blocking
- Lessons: L01, L05. Files: `src/`, adapter entry `blocked`.
- Think: three loops give up to three block sizes. For each, ask which data is reused by the
  loops inside it, and which cache that data should stay in.
- Run: `CHECK`, then `cmake --build --preset release && ./build/release/minigemm_bench --candidate student --variant naive,blocked`
- Done when: oracle passes (including `257x129x193` and the skinny shapes), `blocked` beats
  `naive`, and you can say why your block sizes are what they are.

## 4. Panel packing
- Lessons: L06 (exercise 1: copying into a contiguous layout), L01 (aligned buffers). Files: `src/`.
- Think: your packed order should be the order your inner loop reads. Check one packed block by
  hand, with a partial edge, before you time anything. Background reading: Goto and van de Geijn,
  "Anatomy of High-Performance Matrix Multiplication" (ACM TOMS, 2008).
- Run: `CHECK`, then the stage 3 benchmark again (including its release build).
- Done when: the oracle passes and you have measured with and without packing.

## 5. Register-blocked kernel, scalar first
- Lessons: L06 (exercises 2 and 3), L03 (`__restrict`, reading assembly). Files: `src/`, adapter
  entry `simd`.
- Run: `CHECK`
- Done when: the scalar kernel passes, tails included. It stays as your fallback.

## 6. SIMD kernel and dispatch
- Lessons: L04 (read "how wide?" before touching compile flags), L06 (exercise 4, forcing
  scalar). Files: `src/`, `CMakeLists.txt`.
- Run: `CHECK`, then the same with your forced-scalar build (the switch is your design).
- Also: `cmake --build --preset release`, then on each scalar file
  `objdump -d --no-show-raw-insn build/release/CMakeFiles/minigemm_student.dir/src/NAME.cpp.o | grep -cP '\tv|ymm|zmm'`
  (this also catches AVX scalar maths, which uses only `xmm` registers).
- Done when: both paths pass in both precisions, and the scalar files print `0`.

## 7. Meet the thresholds
- Lessons: L02, L05.
- Run: `cmake --build --preset release && ./build/release/minigemm_bench --candidate student --json build/release/bench.json`
- Done when: the verdict is PASS. Repeat with `--precision both` and keep that report too.
  `ctest` does not run these speed thresholds; only this command does.
- If a floor fails: confirm a `release` build and the `pin:` line, then look at IPC and L1
  misses (stage 2) and at the assembly (are there FMAs on `ymm`/`zmm`?). Change one thing and
  measure again.

## 8. Your tests and sanitizers
- Lessons: 02-tools L01, L02. Files: `tests/`, `CMakeLists.txt` (`add_test`).
- Run: `cmake --preset asan && cmake --build --preset asan && ctest --preset asan`
- Done when: everything passes with no sanitizer report or compiler warning.

## 9. Explain the numbers
- Lessons: L03, L05 ("your machine's two numbers"). Files: `README.md`, `benchmarks/`.
- Spills: vector moves to and from the stack (`[rsp...]`) inside the inner loop.
- Fair comparison: same sizes, precision, core and machine state; one thread
  (`OPENBLAS_NUM_THREADS=1`; Eigen stays single-threaded unless built with OpenMP).
- Run: `objdump -d --no-show-raw-insn -M intel -C build/release/libminigemm_student.a | less`,
  `perf stat` per variant (stage 2), and your OpenBLAS/Eigen comparison.
- Done when: roofline table, assembly notes, comparison, reproduction commands and CI meet
  the checklist in `docs/assignment.pdf`.
