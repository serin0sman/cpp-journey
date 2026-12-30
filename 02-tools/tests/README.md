# tests/ — acceptance suite (the judge)

Deterministic **black-box** tests for the `benchlab` contract in
[`../docs/SPEC.md`](../docs/SPEC.md). They are written in Python 3 (standard library only)
and run the `benchlab` executable as a subprocess. They do not link against or inspect your
source code, so you are free to design the implementation however you like.

**Do not edit the tests or fixtures to make them pass.** The acceptance suite is the judge
for the CLI/output contract. If you believe a test contradicts `docs/SPEC.md`, note it in your
README/design notes rather than silently changing the test.

## Running

From `02-tools/`:

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug --output-on-failure          # one CTest entry per acceptance test

# run the suite directly (same tests, one process; handy while iterating)
python3 tests/run_acceptance.py --list
python3 tests/run_acceptance.py --benchlab build/debug/benchlab
python3 tests/run_acceptance.py --benchlab build/debug/benchlab run.exact_samples_stdout
```

CTest registers one entry per test id (`cli.*`, `config.*`, `run.*`, `compare.*`,
`inprocess.*`). The first push of this scaffold is expected to fail every entry because
`src/main.cpp` is only a stub.

The same suite runs against any preset's binary, e.g.
`ctest --preset asan --output-on-failure` after `cmake --build --preset asan`.

## Layout

```
tests/
├── run_acceptance.py     # runner + registry loader (--list, --benchlab, test ids)
├── harness.py            # CLI runner, strict JSON loader, report/baseline/Markdown validators
├── cases_cli.py          # help, version, usage errors, option validation
├── cases_config.py       # malformed configs, location-bearing errors, unknown callable
├── cases_run.py          # sampling, metrics, metadata, failures, reports
├── cases_compare.py      # baselines, decisions, exit codes, record, markdown
├── README.md
└── fixtures/
    ├── workloads/        # child programs the configs run (python3 scripts)
    ├── configs/          # valid configs for run/record/compare
    ├── bad_configs/      # one fixture per rejection class (JSON + semantic)
    └── baselines/
        ├── baseline_1ms.json, baseline_20ms.json, baseline_mixed.json, baseline_extra_case.json
        └── bad/          # malformed baselines (syntax, schema, zero median, ...)
```

Fixtures with known line numbers (`bad_configs/*.json`, `baselines/bad/*.json`) are used to
check location-bearing diagnostics; keep their line layout if you extend them.

## What is covered (and what is not)

Covered: the CLI surface and exit codes; strict config validation with locations; subprocess
sampling (including the `stdout` metric and unit conversion), argv passthrough, environment
overlay, config-relative `cwd`, warmup/repetition counts, large output without pipe deadlock,
wall-time samples; child failure handling (non-zero exit, signal, timeout, invalid output,
spawn failure, continue-after-failure); baseline reading/writing and safety; the decision rule
(regression, improvement, no-change, practical/statistical gates, CLI overrides, insufficient
samples); JSON/Markdown report requirements; metadata and seed; stdout/stderr conventions;
unknown in-process callable rejection.

Deliberately **not** covered (see `docs/SPEC.md` §13): statistical accuracy on hand-computed
inputs, the planted 10 %/1 % demonstration, the config-parser fuzz target, golden report
tests, sanitizers/clang-tidy, CI, the README comparison, and in-process mode behaviour other
than rejecting an unknown callable (isolation, warmup, repetitions, throwing callables, demo
workload). Those are required by `docs/assignment.pdf` and are yours to implement/test.

## Why the decisions are deterministic

The acceptance tests do not measure wall-clock thresholds for decisions. They use the
`stdout` metric with `fixtures/workloads/emit_band.py`, which emits `base + (pid % 5000)` ns.
Baseline fixtures and candidate bands are either separated by ~20x (clear regression or
improvement) or overlap within 0.5 % (clear no-change), so the verdict does not depend on the
machine or load. The only clock checks are: wall-time samples are positive, and a 250 ms
timeout against a child that would sleep 10 s finishes within a generous 6 s bound (a test of
timeout enforcement, not benchmark accuracy). See `docs/SPEC.md` §12.
