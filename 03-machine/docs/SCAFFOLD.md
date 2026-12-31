# Level 3 scaffold — oracle, benchmark harness, acceptance thresholds

Level 3 gives you the **measuring instruments** for `minigemm`, not a design for it:

- a deterministic **correctness oracle** (reference `float`/`double` GEMM + tolerance checker);
- a reproducible single-thread **benchmark harness** (warmup, repetitions, median/spread, GFLOP/s, JSON report);
- **acceptance thresholds** in one editable config file, including a correctness gate and performance floors.

There is no library API, kernel skeleton or dispatch skeleton. You design `minigemm`, put its
headers in `include/minigemm/` and sources in `src/`, and expose each measured stage through a
small adapter table that the checker and harness call. See the assignment sheet
([`assignment.pdf`](assignment.pdf)) for requirements, milestones and deliverables.

---

## 1. What is in the box

| Path | What it is | Yours to edit? |
|---|---|---|
| `adapter/adapter.hpp` | The integration contract: GEMM signatures, buffer and `C` semantics, variant table, `not_implemented`. | **No** — keep it as the contract. |
| `adapter/student_adapter.cpp` | **Your entry point.** Wire your `naive`, `blocked` and `simd` stages here. Starts as a stub. | **Yes.** |
| `adapter/oracle_adapter.cpp` | A single `oracle` variant backed by the reference GEMM, for harness self-tests. | No. |
| `oracle/gemm_oracle.hpp` | Reference `float`/`double` GEMM (simple `i, j, k` loop) and deterministic input generation. | No — it is the oracle. |
| `oracle/checker.hpp`, `checker.cpp` | Element-wise tolerance comparison and the per-variant case runner. | No. |
| `harness/minigemm_oracle_check.cpp` | `minigemm_oracle_check` CLI: correctness acceptance. | No (extend via your own tests). |
| `harness/minigemm_bench.cpp` | `minigemm_bench` CLI: gate, timing, statistics, threshold evaluation, JSON report. | No. |
| `harness/thresholds.json` | Tolerances, correctness cases, benchmark defaults, acceptance thresholds, calibrated peak. | Recalibrate only with justification (see §5). |
| `harness/config.*`, `json.hpp`, `aligned_buffer.hpp`, `bench_stats.*` | Support code for config, JSON, aligned operands and statistics. | No. |
| `tests/scaffold_selftest.cpp` | Self-tests for the scaffold itself (`ctest -L scaffold`). | Add your own tests alongside. |
| `CMakeLists.txt`, `CMakePresets.json`, `.clangd`, `.gitignore` | Build scaffold: debug / release / asan / tsan, CTest registration. | Extend for your tests and ISA flags. |
| `include/minigemm/`, `src/`, `tests/`, `benchmarks/` | **Your library and measurements.** | **Yes.** |

`CMakeLists.txt` compiles `adapter/student_adapter.cpp` plus every `src/**/*.cpp` into the
`minigemm_student` target and puts `include/` and `adapter/` on its include path. Adding a
source file under `src/` is enough; no CMake edit is required.

---

## 2. The integration contract

The whole contract is in [`adapter/adapter.hpp`](../adapter/adapter.hpp). It is deliberately
small: one function signature per precision, one variant table, one exception type.

```cpp
using GemmFloat  = void (*)(int m, int n, int k, const float*  a, const float*  b, float*  c);
using GemmDouble = void (*)(int m, int n, int k, const double* a, const double* b, double* c);

struct Variant {
  std::string_view name;      // benchmark label; acceptance needs "naive", "blocked", "simd"
  GemmFloat  gemm_float;
  GemmDouble gemm_double;
};

struct not_implemented : std::logic_error { using std::logic_error::logic_error; };

std::span<const Variant> oracle_variants();   // provided
std::span<const Variant> student_variants();  // YOU implement in adapter/student_adapter.cpp
```

**Semantics of a call**

- `C = A * B`, row-major, tightly packed, **`beta = 0`** (overwrite `C`, never accumulate).
- `A` is `m × k` (row stride `k`), `B` is `k × n` (row stride `n`), `C` is `m × n` (row stride `n`).
- `m, n, k >= 0`.
- `A`, `B`, `C` are **64-byte aligned**, non-null and pairwise non-overlapping, even when a
  dimension is zero. Only `m*k` elements of `A`, `k*n` of `B` and `m*n` of `C` are yours to
  touch.
- Before every **correctness check** (oracle checker and benchmark gate) `C` is pre-filled with
  quiet NaN. Write every one of the `m*n` elements, including zeroing `C` when `k == 0`.
  Unwritten elements or `beta = 1` accumulation fail immediately.
- Calls are **single-threaded** for the required acceptance: the harness times one call on the
  calling thread. Do not spawn threads inside the required variants. Threading is the optional
  extension after Module 04 and is measured separately.
- Return without dereferencing anything when a dimension is zero.
- Do **not** throw for valid inputs. Throwing `not_implemented` marks the variant **PENDING**
  (use it for stages you have not built yet); any other exception is a **FAIL**.
- Return a non-empty, static-lifetime table with unique, non-empty labels and non-null function
  pointers.

**Wiring example** (illustrative; your library API is your choice):

```cpp
// adapter/student_adapter.cpp
#include "adapter.hpp"
#include "minigemm/gemm.hpp"   // your header in include/minigemm/

namespace {

void naive_float(int m, int n, int k, const float* a, const float* b, float* c) {
  minigemm::gemm_naive(m, n, k, a, b, c);
}
void naive_double(int m, int n, int k, const double* a, const double* b, double* c) {
  minigemm::gemm_naive(m, n, k, a, b, c);
}
// ... blocked_float / blocked_double, simd_float / simd_double ...

const minigemm_adapter::Variant kVariants[] = {
    {"naive", &naive_float, &naive_double},
    {"blocked", &blocked_float, &blocked_double},
    {"simd", &simd_float, &simd_double},
};

}  // namespace

std::span<const minigemm_adapter::Variant> student_variants() { return kVariants; }
```

The labels `naive`, `blocked` and `simd` are **benchmark labels**, not a required library API.
Name your functions, headers and types however you like. Start with only the `naive` entry and
add `blocked` and `simd` as you build them: the correctness checker accepts any set of
variants; the benchmark acceptance requires all three labels.

**ISA flags: per function or per file, never the whole target.** The scaffold forces no ISA.
The adapter and every `src/**/*.cpp` are in one target, `minigemm_student`, so a flag on that
target reaches your scalar fallback too. The compiler may then auto-vectorise it, and it encodes
even plain `float` arithmetic with AVX instructions, so the "safe" path dies with `SIGILL` on an
older CPU while passing on yours. Use either of these:

- a target attribute on just the SIMD functions: `__attribute__((target("avx512f")))`;
- flags on just the SIMD files, in `CMakeLists.txt`:

```cmake
set_source_files_properties(src/my_kernel_avx512.cpp
  PROPERTIES COMPILE_OPTIONS "-mavx512f;-mfma")
```

With per-file flags, keep `inline` functions and templates that baseline code also uses out of
the flagged files: the linker keeps one copy of each, and it may be the AVX one. The code that
tests the CPU and picks a kernel must be built without ISA flags.

Requirement R2 asks for a scalar path that works without AVX-512. Check what is really in an
object file (a scalar file should print `0`):

```sh
objdump -d --no-show-raw-insn build/release/CMakeFiles/minigemm_student.dir/src/NAME.cpp.o | grep -cP '\tv|ymm|zmm'
```

The oracle, checker and harness are baseline x86-64 and never execute AVX-512 themselves.

---

## 3. What the oracle check does

`minigemm_oracle_check` is the correctness acceptance tool.

For every variant exposed by the chosen adapter and every selected precision, in order:

1. Allocate 64-byte aligned `A`, `B`, `C`, `reference` buffers, with a 64-byte guard zone on
   each side of `A`, `B` and `C`; fill `A` and `B` with a
   deterministic `splitmix64` sequence in `[-1, 1)` using fixed seeds (shared with the
   benchmark gate, so both feed the same inputs).
2. Compute the reference `C_ref = A * B` with `oracle/gemm_oracle.hpp` **before** calling the
   candidate (pristine inputs).
3. Fill `C` with NaN, call your variant.
4. Compare element-wise against `C_ref`:
   `|got - ref| <= atol + rtol * |ref|`. NaN in either operand fails. `k == 0` must zero-fill
   `C`; zero dimensions must not be touched.
   The guard zones are then checked, also for empty operands. A write outside `A`, `B` or `C`
   fails the case. A read outside `A` or `B` gets NaN, so it fails the case if it reaches `C`.
   ASan builds abort at the first such read or write, naming your source line.
5. A mismatch records a failed case and continues with the next case. `not_implemented` records
   a pending case and stops that variant/precision. Any other exception is a failure.

Default precision is `both`; the default edge-case matrix is in `harness/thresholds.json`
(16 cases): all zero-dimension combinations, `1×1×1`, odd non-square shapes in both
orientations, skinny shapes (`1×64×128`, `64×1×128`, `64×128×1`), block-tail shapes, and
`512×512×512`. The checker validates **every** variant exposed, including extras.

It does not require the three acceptance labels; it prints which required labels are missing
so you can see what the benchmark still needs. `--verbose` prints every case and its worst
error/tolerance ratio.

```sh
./build/debug/minigemm_oracle_check --candidate oracle   # scaffold self-check (passes)
./build/debug/minigemm_oracle_check --candidate student  # your adapter (PENDING until wired)
./build/release/minigemm_oracle_check --candidate student   # both precisions, full matrix
```

`ctest` registers `oracle_selfcheck` (oracle) and `student_correctness` (your adapter) — see §6.

---

## 4. What the benchmark harness does

`minigemm_bench` measures the adapter and, in acceptance mode, applies the thresholds.

### 4.1 Modes

| Mode | When | What happens | Exit code |
|---|---|---|---|
| **acceptance** | `--candidate student` (default), no `--variant`, no `--no-gate` | Correctness gate at `benchmark.acceptance_case`; warmup + timed repetitions; statistics; floor/speedup/spread checks; `PASS` / `FAIL` / `PENDING` verdict. | `0` only on PASS |
| **self-test** | `--candidate oracle` | Times the reference adapter; thresholds are never applied. | `0` if every requested row completed |
| **report-only** | `--variant …` and/or `--no-gate` | Prints numbers without a threshold verdict; useful for per-stage profiling and `perf stat`. | `0` only if every requested row completed |

### 4.2 Measurement method

- One timed region per repetition, around a single call through the variant's function pointer;
  wall clock from `std::chrono::steady_clock`. The harness itself is single-threaded.
- `warmup` untimed calls (default 3) then `repetitions` timed calls (default 15), per
  variant × precision × shape. `--warmup` and `--reps` override.
- `C` is **not** reset between timed calls (`beta = 0` kernels overwrite it); the gate checks
  overwrite/NaN semantics before timing.
- GFLOP/s per repetition: `2 * m * n * k / seconds / 1e9`; rows report the median of the
  per-repetition GFLOP/s, plus min, max, p25, p75, mean and sample standard deviation.
- `spread = (max - min) / median` (relative spread, shown as a percentage).
  `% peak = 100 * median GFLOP/s / single_core_peak_gflops[precision]`.
- **Pinning.** The bench pins **itself** (`sched_setaffinity`) to `--core N` if given, else to
  `benchmark.pin_core` (CPU 8 in `thresholds.json`). It does this after starting, so it
  **overrides `taskset`**: `taskset -c 2 minigemm_bench` still runs on CPU 8. To choose a CPU,
  use `--core 2`. To leave placement to `taskset`, add `--core -1`. The `pin:` line of the output
  says where it really ran. If the CPU cannot be used (for example it is outside your cgroup's
  cpuset) the bench warns and continues unpinned.
- **Release vs Debug.** Warmup, median/spread and the threshold verdict are only meaningful in
  a Release build. Debug/ASan runs are for correctness; the harness prints a note, and the
  performance floors will normally fail in Debug. Use `--preset release` for acceptance.
- **Correctness gate.** In acceptance mode, before timing, each selected variant is checked at
  `benchmark.acceptance_case` with the same comparator and tolerance. A gate failure or pending
  variant is not timed. `--no-gate` skips it in report-only mode.
- **Not measured by the harness:** `perf` counters, cold-cache curves, multi-thread scaling.
  Use `perf stat` around a single-variant report-only run (for example with `--no-gate`) and
  keep the counters in `benchmarks/`.

### 4.3 Statistics

Quantiles use linear interpolation between order statistics (`position = fraction * (n - 1)`);
the median is the 0.5 quantile. The sample standard deviation uses `n - 1`. All definitions are
in `harness/bench_stats.hpp`.

### 4.4 JSON report

`--json PATH` writes the full run: `mode`, `candidate`, `build_type`, `config` (warmup, reps,
precision, pinning, sizes, acceptance case), `gate.results`, `results` (one object per
variant/precision/shape with median/min/max/p25/p75/mean/stddev, relative spread and a result
checksum), `checks` (each acceptance check with outcome and numbers), and `verdict`
(`status`, `message`, `exit_code`). Report-only and self-test runs have an empty `checks`
array. The report is written even when the verdict is FAIL or PENDING.

Example:

```sh
./build/release/minigemm_bench --candidate student --json build/release/bench.json
```

---

## 5. Tolerances and acceptance thresholds

Everything lives in [`harness/thresholds.json`](../harness/thresholds.json). It is the single
source of truth for both tools; `--config PATH` selects an alternative copy.

### 5.1 Correctness tolerance

| Precision | `atol` | `rtol` |
|---|---|---|
| `float` | `1e-3` | `1e-4` |
| `double` | `1e-9` | `1e-10` |

Formula: `|got - ref| <= atol + rtol * |ref|` (element-wise). The tolerance is deliberately
generous enough to accept different summation orders, register blocking and FMA contraction:
on the reference machine the worst observed tolerance ratio for a blocked/FMA `float` kernel
at `512³` was about `0.007` (i.e. ~140× inside the bound), and `double` was near exact. Do not
tighten it to hide precision problems; state in your README what you measured.

### 5.2 Correctness cases

`correctness.cases` is the edge-case matrix used by the checker and by `scaffold_selftest`:
all zero-dimension combinations, `1×1×1`, odd non-square shapes (`7×5×3`, `3×5×7`, `33×65×17`,
`65×33×17`), skinny shapes, block tails (`257×129×193`), and `512×512×512`. Add cases if you
want; keep at least one of each category for your own tests.

### 5.3 Benchmark defaults

| Key | Value | Meaning |
|---|---|---|
| `warmup` | 3 | Untimed calls per measurement |
| `repetitions` | 15 | Timed calls per measurement |
| `precision` | `"float"` | Default benchmark precision (`float`, `double` or `both`) |
| `pin_core` | 8 | Logical CPU to pin; `null` disables pinning (or `--core N` / `--core -1`) |
| `sizes` | `128³`, `256³`, `512³` | Shapes reported by default (`--sizes 64,128` or `--sizes 1024x512x256` overrides) |
| `acceptance_case` | `512³` | Shape at which the gate and the threshold checks are evaluated; added to the run automatically in acceptance mode |

`--precision both` runs both precisions and evaluates the thresholds for each. The default
acceptance run is `float`; the checker already covers both precisions. For the full picture
use `--precision both` and keep both reports.

### 5.4 Acceptance thresholds

| Check | Setting | Value (reference machine) |
|---|---|---|
| Required labels | `required_labels` | `naive`, `blocked`, `simd` (must all be exposed) |
| Single-core peak | `single_core_peak_gflops` | `float` 180.0, `double` 90.0 GFLOP/s |
| Floor, `naive` | `min_fraction_of_peak.naive` | 0% (no floor; it only has to be correct) |
| Floor, `blocked` | `min_fraction_of_peak.blocked` | 5% → 9.0 GFLOP/s float |
| Floor, `simd` | `min_fraction_of_peak.simd` | 20% → 36.0 GFLOP/s float |
| Speedup | `min_speedup_over_naive` | 1.5× (fastest required stage vs `naive`) |
| Spread | `max_relative_spread` | 0.50 (50% `(max-min)/median` of the fastest required stage; `null` disables) |

Evaluation at `acceptance_case`, per selected precision:

1. Every required label is exposed and passes the correctness gate.
2. For each required label, its **median** GFLOP/s is at least its floor × peak.
3. The fastest required label is at least `min_speedup_over_naive ×` the `naive` median.
4. If `max_relative_spread` is not `null`, the fastest required label's relative spread is at
   most the limit.

Missing labels or `not_implemented` stages are **PENDING** (not FAIL): the ladder is expected
to be built in stages. Any mismatch, exception, failed floor, failed speedup or spread is
**FAIL**. Extra (non-required) variants are measured and correctness-checked; a gate failure on
an extra variant is a FAIL, a pending extra variant is ignored for the acceptance verdict.

### 5.5 Why these numbers (calibration)

On the reference machine (Ryzen 9 7950X3D, 16 cores / 32 threads, AVX-512, ~5.7 GHz single-core
boost):

- Zen 4 sustains ~32 `float` FLOP/cycle per core (2× 256-bit FMA pipes; one 512-bit FMA per
  cycle gives the same 32 FLOP/cycle), so peak ≈ `5.7 GHz × 32 ≈ 180 GFLOP/s` for `float`;
  `double` is half that (8 lanes vs 16), ≈ 90 GFLOP/s. The config uses slightly conservative
  180/90 values; derive your own from frequency and FMA width for the roofline.
- A plain `i, j, k` naive triple loop measured ~1.2–1.4 GFLOP/s at `512³` through a function
  pointer (it is cache-hostile and not vectorised).
- A simple blocked `i, k, j` scalar loop reached ~30 GFLOP/s (auto-vectorised at `-O3`); an
  `i, k, j` triple loop can reach ~30–55 GFLOP/s when `-O3` vectorises it.
- A quick 8×32 AVX-512 microkernel with packed panels reached ~130–140 GFLOP/s (~75% of the
  calibrated peak) at `512³`.

The floors are **acceptance floors, not targets**. They are set below a competent first SIMD
microkernel because the ladder is built in stages and because an auto-vectorised `i, k, j`
naive loop is already reasonably fast on this machine — that is why the speedup gate is only
1.5× and why stage-to-stage improvement is assessed from your measured table and roofline, not
from a brittle relative gate. Your goal is to push toward the roofline, not merely to clear
the floors.

### 5.6 Recalibrating

If you run on different hardware (or a different boost/frequency regime):

- Recompute `single_core_peak_gflops` from the actual CPU frequency and FMA width, and adjust
  `min_fraction_of_peak` if the machine's vector width differs (e.g. no AVX-512).
- Keep the change visible in the config and state what you changed and why in your README. Do
  not lower a floor to hide a slow or incorrect kernel; the written roofline and assembly
  analysis is what the reviewer checks against your numbers.
- `--config PATH` lets you keep an alternative calibration (e.g. `harness/thresholds.laptop.json`)
  without touching the reference values; if you add a file, document it.

---

## 6. Running it

### 6.1 Build and scaffold self-tests

```sh
cd 03-machine
cmake --preset debug
cmake --build --preset debug

ctest --preset debug -L scaffold --output-on-failure   # 3 pass: scaffold_selftest, oracle_selfcheck, harness_selftest
ctest --preset debug --output-on-failure               # 3 pass + student_correctness FAIL (pending adapter)
```

The `ctest` labels are `scaffold` (scaffold health, always green) and `acceptance` (your
adapter; fails/pends until you implement it). `acceptance` checks **correctness only**: the speed
floors, speedup, spread and the three required labels are checked only by `minigemm_bench` (§4),
so a green `ctest` does not mean the benchmark passes. Presets: `debug`, `release`, `asan` (ASan+UBSan),
`tsan` (TSan; only relevant if you take the threading extension). Build and test commands are
the same for every preset; use `--preset release` for benchmarks.

### 6.2 Build/run self-checks (no student code needed)

```sh
./build/debug/minigemm_oracle_check --candidate oracle
./build/debug/minigemm_bench --candidate oracle --precision float --sizes 128
```

Both should succeed; the harness self-test also runs as `harness_selftest` in CTest and writes
`build/<preset>/harness-selftest.json`.

### 6.3 Your workflow

```sh
# 1. Correctness in debug while iterating (fast feedback; Debug numbers are not meaningful)
cmake --build --preset debug
./build/debug/minigemm_oracle_check --candidate student

# 2. Release acceptance
cmake --preset release && cmake --build --preset release
ctest --preset release -L acceptance --output-on-failure
./build/release/minigemm_oracle_check --candidate student
./build/release/minigemm_bench --candidate student --json build/release/bench.json

# 3. Full picture: both precisions, all three stages, JSON report
./build/release/minigemm_bench --candidate student --precision both --json build/release/bench-both.json
```

While building the ladder, the checker can be green before the benchmark: the checker checks
the variants you expose, while the benchmark acceptance needs all three labels. Use the
profiling mode to measure a stage on its own:

```sh
./build/release/minigemm_bench --candidate student --variant blocked --sizes 128,256,512
./build/release/minigemm_bench --candidate student --variant simd --no-gate --sizes 512 --warmup 2 --reps 5
```

### 6.4 `perf` counters

The harness reports wall-clock time only. `perf stat` counts the **whole process**, not your
kernel: start-up, reading the config, allocating and filling `A` and `B`, every warmup and timed
call, and summing `C` for the checksum. `--no-gate` keeps the oracle multiply out of it.

```sh
perf stat -e cycles,instructions,L1-dcache-loads,L1-dcache-load-misses,cache-misses,branch-misses -- \
  ./build/release/minigemm_bench --candidate student --variant simd --no-gate \
  --sizes 512 --warmup 0 --reps 1
```

Setup is not small. On the reference machine it was most of the cycles of a one-call run at 64³,
and roughly 17 million cycles at 512³, which is more than one call of a fast kernel needs. To
count the kernel alone, run twice with different `--reps` and divide the difference:

```
per call = (count with --reps 21  -  count with --reps 1) / 20
```

`cache-misses` does not count L1 misses; use the `L1-dcache-*` pair for those. Run the same
commands for `naive`, `blocked` and `simd` and keep the output in `benchmarks/`.
`perf_event_paranoid` may restrict some events on some systems; if a counter is unavailable,
record which events you could collect and note the restriction. For a cleaner counter run you
may prefer a small standalone driver that calls your kernel in a loop; if you do, keep the
harness numbers as the reproducible acceptance numbers and say how the driver differs.

### 6.5 Sanitizers

```sh
cmake --preset asan && cmake --build --preset asan && ctest --preset asan -L scaffold
ctest --preset asan -L acceptance --output-on-failure
```

`ctest --preset tsan -L acceptance` is only meaningful once you add threads (optional
extension). The scaffold itself is single-threaded.

---

## 7. What is still yours to build

The scaffold stops at the adapter table. Everything in the assignment that is not oracle,
harness or thresholds is your design:

- the `minigemm` public API and headers (`include/minigemm/`), kernels and dispatch;
- `naive`, cache-blocked (+ panel packing) and register-blocked SIMD microkernels for `float`
  and `double`, behind the adapter labels;
- the scalar fallback and a forced-scalar build/test path;
- your own unit tests in `tests/` (register them in `CMakeLists.txt` with `add_test`);
- benchmark tables and JSON reports you want to keep in `benchmarks/`, `perf` counters;
- the roofline calculation and table, assembly inspection notes, OpenBLAS/Eigen comparison
  (same machine, single-threaded, versions and conditions stated);
- the README design narrative and reproduction commands;
- optionally, after Module 04, a threaded extension measured separately.

The acceptance floors only check that the ladder is correct and roughly in the right
performance regime. The roofline, assembly, comparison and README are reviewed manually.

---

## 8. Workflow checklist

1. **Naive + oracle.** Implement a naive kernel, wire the `naive` variant, and get
   `minigemm_oracle_check --candidate student` green for both precisions. In Release, baseline
   `minigemm_bench --candidate student` will still say PENDING (missing `blocked`, `simd`) —
   use `--variant naive --no-gate` (or report-only) to record the naive GFLOP/s and spread.
2. **Blocked + packing.** Add `blocked`; keep the checker green; measure it in Release and
   compare with naive (`--variant naive,blocked`). Record block sizes and the cache story.
3. **SIMD + fallback.** Add `simd`; the checker now covers all three labels; in Release,
   `minigemm_bench --candidate student` must pass the acceptance thresholds (gate, floors,
   speedup, spread). Handle tails (the matrix includes `257×129×193` and skinny shapes) before
   tuning. Verify the scalar build passes the same checker.
4. **Roofline + comparison.** Recompute peak/bandwidth for this machine, derive arithmetic
   intensity, explain the remaining gap with `perf` and your measurements; compare with
   OpenBLAS/Eigen single-threaded.
5. **Assembly, tests, write-up.** Inspect the microkernel assembly (FMAs, spills, loop
   overhead, blocking), finish tests/CI/README, rerun everything, and optionally start the
   threading extension after Module 04.

---

## 9. Troubleshooting

- **`[PENDING]` in `minigemm_oracle_check`** — a variant threw `not_implemented` (the shipped
  stub does). Implement it in `adapter/student_adapter.cpp`; use `--verbose` to see the case.
- **`PENDING` in `minigemm_bench`** — either a required label is missing from `kVariants`, or a
  required stage is not implemented. Check the `required:` line and the gate output.
- **`FAIL` floor only in Debug** — expected: optimization is off and acceptance numbers are
  only meaningful in Release. Rebuild with `--preset release` and check the `build:` header.
- **`Illegal instruction` on another machine** — ISA flags reached baseline code; see §2.
- **`wrote outside C` / `wrote outside A or B`** — a kernel or packing loop ran past an operand,
  often in a tail. Run the `asan` preset to get the source line.
- **`could not pin to cpu 8`** — the requested logical CPU is not available (different
  machine/affinity). Pick a valid CPU with `--core N`, or use `--core -1` / set `pin_core` to
  `null`; state the core and conditions in your README.
- **Config errors** — `load_config` reports `file: field: problem`; JSON has no comments, so
  describe calibration notes in the `notes` string or in `SCAFFOLD.md`/README. Every required
  key must be present.
- **Tails / odd sizes crash** — your kernel wrote past `m*n` or assumed multiples of the
  microkernel block. Handle tails by masking or falling back to a safe loop; the edge-case
  matrix deliberately includes `1×64×128`, `33×65×17` and `257×129×193`.
- **`--sizes` and the acceptance case** — in acceptance mode the acceptance case is added to
  the requested sizes automatically (thresholds are evaluated there). In report-only mode no
  case is added.
- **A 1024³ run is slow for the naive stage** — expected; add `1024` with `--sizes` when you
  want it, or `--variant simd` for a quick large-SIMD run.

---

## 10. Related documents

- [`../README.md`](../README.md) — module overview and quick commands.
- [`assignment.pdf`](assignment.pdf) — requirements R1–R9, deliverables, milestones, acceptance criteria.
- [`../adapter/adapter.hpp`](../adapter/adapter.hpp) — the contract in code.
- [`../harness/thresholds.json`](../harness/thresholds.json) — tolerances, cases, benchmark settings, thresholds.
