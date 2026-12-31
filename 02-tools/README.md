# TOOLS — `benchlab`

*Capstone: benchmark runner + statistical regression detector · scaffold level 2 (spec'd) · status: **not started***

**Sequence:** Module 02 of 06 — assumes modules 01–02.

**Assignment sheet:** [docs/assignment.pdf](docs/assignment.pdf) · **Specification:** [docs/SPEC.md](docs/SPEC.md)

> **Driving question:** Can one command decide, with a stated confidence, whether a code change is a real performance regression rather than noise — and gate CI on that answer?

## Step 1: lessons, Step 2: capstone

1. Do [`lessons/`](lessons/) 01 to 07 in order (each has its own `README.md`); they build on all of module 01.
2. Then build `benchlab` following [`docs/STAGES.md`](docs/STAGES.md).

## Scope

- Case definitions, warmup, repetitions (adaptive counts are an optional extension), per-case measurement
- Median/MAD/IQR + bootstrap confidence interval
- Baseline storage; change detection with effect size and a statistical test
- JSON + Markdown report; non-zero exit on a real regression
- Fuzz the config parser

## Done when

- Reliably detects a planted 10% regression; does not flag a 1% noise change
- Fuzz-clean parser; unit tests for the statistics; sanitizers + clang-tidy clean
- CI matrix green; report reproducible by another user
- README compares it honestly with `hyperfine` and Google Benchmark

## What you are given (Level 2 — spec'd)

- **[`docs/SPEC.md`](docs/SPEC.md)** — the normative contract: commands and flags, JSON
  config, metric sources, baseline file, JSON + Markdown report schemas and required fields,
  the decision rule (practical + statistical evidence, configurable threshold), exit codes,
  failure and timeout handling, run metadata, and the in-process contract. The acceptance
  tests in `tests/` encode this spec; when in doubt, SPEC + tests are the source of truth.
- **`tests/`** — 55 deterministic, black-box acceptance tests (Python 3 standard library, one
  CTest entry per test) plus fixtures:
  - `tests/fixtures/configs/` — valid `run`, `record` and `compare` configs;
  - `tests/fixtures/bad_configs/` — one fixture per rejection class (JSON syntax, unknown /
    missing fields, wrong types and ranges, bad `mode`/`metric`/`cwd`/`env`, duplicate names,
    in-process misuse);
  - `tests/fixtures/baselines/` — sample baselines (1 ms / 20 ms bands, mixed, extra case) and
    malformed baselines under `baselines/bad/`;
  - `tests/fixtures/workloads/` — small Python child programs used as benchmark cases.

  See [`tests/README.md`](tests/README.md) for layout, run commands and what is deliberately
  *not* tested.
- **Build scaffold** — `CMakeLists.txt` (target `benchlab`, warnings, optional ASan/UBSan or
  TSan), `CMakePresets.json` (`debug`, `release`, `asan`, `tsan`), `.clangd` (compilation
  database at `build/debug`), `.gitignore`. `CMakeLists.txt` also injects the build-identity
  macros the report metadata needs: `BENCHLAB_VERSION`, `BENCHLAB_BUILD_TYPE`,
  `BENCHLAB_COMPILER`, `BENCHLAB_HOST_OS`, `BENCHLAB_HOST_ARCH` (see SPEC §10).
- **`src/main.cpp`** — a stub, and only a stub: every invocation prints "not implemented" and
  exits 2, proving the target builds. Replace it. **There is no implementation skeleton**: no
  headers, config parser, runner, statistics, decision or report code. Architecture, module
  boundaries, data structures and internal API are yours.
- `include/benchlab/` and `benchmarks/` are empty placeholders for your headers and
  benchmark experiments.

## Build and test

From `02-tools/`:

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug --output-on-failure      # 55 failures = the assignment
```

Other presets: `release`, `asan` (ASan+UBSan), `tsan`. Run the acceptance suite directly with

```sh
python3 tests/run_acceptance.py --list
python3 tests/run_acceptance.py --benchlab build/debug/benchlab
```

**Initial expected state.** The scaffold configures and builds with zero warnings. All 55
acceptance tests fail against the stub: `benchlab` prints "not implemented" and exits 2 for
every invocation, so the CLI, config, run, compare and record expectations are unmet. The
failures are the assignment, not harness errors — tests that expect exit 2 for a usage or
config error additionally require the offending option/field and a `path:line:col` location,
which the stub does not produce. As you implement `docs/SPEC.md`, the suite turns green. Do
not edit the tests or fixtures to make them pass.

## What you own

Everything below is required by [`docs/assignment.pdf`](docs/assignment.pdf); the provided
acceptance suite does **not** replace it (see SPEC §13 for the exact split):

- **Config parser** — strict, hand-written (or justified), location-bearing errors; a fuzz
  target for arbitrary bytes.
- **Runner** — subprocess mode (argv without a shell, timeouts, stdout/stderr capture, child
  failure handling) and in-process mode (your registration API, isolation guarantee, demo
  workload). Adaptive sample counts are an optional extension: the provided schema fixes the
  measured count in `repetitions`; if you add adaptive repetitions, document the extra config
  field.
- **Statistics** — median, MAD, IQR, bootstrap CI, Cliff's delta, a documented two-sided test;
  unit tests with hand-computed/independently computed expected values; seeded resampling.
- **Decision and gate** — baseline storage, comparison, practical + statistical rule,
  documented exit codes, CLI threshold overrides.
- **Reports** — JSON and Markdown with run metadata, raw samples, decision and reason.
- **Tooling** — golden/regression tests for reports, sanitizers and clang-tidy clean, CI
  matrix, and a README with the method, assumptions, limitations, the planted 10 %/1 %
  demonstration, and an honest comparison with `hyperfine` and Google Benchmark.

Start with `docs/SPEC.md` §12 (what the acceptance suite checks) and §13 (what it does not),
then read the tests under `tests/`; they are the executable form of the contract.
