# benchlab in stages

Work top to bottom. `docs/SPEC.md` is the contract; lessons are in `../lessons/`; "core Lnn" means
module 01. Commands run from `02-tools/`. File names are suggestions: the design is yours. Start with
`cmake --preset debug`; rebuild before each test command. The acceptance tests need `python3`.

## 0. Read and set up
- Goal: read SPEC §1-6 and `tests/README.md`; see all 55 tests fail.
- Lessons: L01, L07 (git, formatting). Files: `CMakeLists.txt` (a library of your code, a Catch2 test program with `TEST_PREFIX "unit."`).
- Run: `cmake --build --preset debug && ctest --preset debug`
- Done when: it builds without warnings and you have one unit test of your own running (`ctest --preset debug -R '^unit\.'`).

## 1. Command line
- Goal: help, version, usage errors, exit code 2 (SPEC §2-3).
- Lessons: L03, core L07, L13. Files: `src/main.cpp`, `src/cli.*`.
- Run: `cmake --build --preset debug && ctest --preset debug -R '^cli\.'` (12 tests)
- Done when: 12 pass. `std::from_chars` accepts `nan` and `inf` for a `double`: check the range yourself.

## 2. JSON parser
- Goal: read a file into a tree of values; syntax errors with `path:line:column`.
- Lessons: L04, L02, core L07, L08. Files: `src/json.*`, `tests/unit/`, `fuzz/`.
- Run: `cmake --build --preset debug && ctest --preset debug -R '^config\.(missing_file|invalid_json|empty_file|binary_garbage|error_writes)'` (5 tests)
- Done when: 5 pass, your parser tests pass, and a fuzz target runs for minutes without a finding.
- Plan for: every value remembers where it started (later errors point at it); a nesting limit; a 64-bit
  `seed` does not survive a `double`; string escapes including `\uXXXX` and UTF-8 (no lesson covers this: RFC 8259).

## 3. Config validation
- Goal: the schema of SPEC §4, every rejection located and naming the field.
- Lessons: L03 (paths), L04, core L05. Files: `src/config.*`.
- Run: `cmake --build --preset debug && ctest --preset debug -R '^config\.reject|^inprocess\.'` (5 tests)
- Done when: 5 pass. An unknown callable is rejected, so you need at least the list of registered names.

## 4. Subprocess runner
- Goal: warmup and repetitions, environment and `cwd`, both metrics, timeouts (SPEC §5).
- Lessons: L05, L03, L06 (timing). Files: `src/process.*`, `src/runner.*`.
- Run: `cmake --build --preset debug && ctest --preset debug -R '^run\.stdout_summary'` (1 test)
- Done when: it passes and your own tests cover spawn, timeout and large output.
- Plan for: draining stdout and stderr *while* the child runs (L05 `drain`); `argv[0]` found through the
  child's `PATH`; telling a failed exec from a failing program; grandchildren that keep a pipe open.

## 5. Statistics
- Goal: median, MAD, IQR, min, max, seeded bootstrap interval (SPEC §7.1).
- Lessons: L06, core L11. Files: `src/stats.*`, `tests/unit/`.
- Run: `cmake --build --preset debug && ctest --preset debug -R '^unit\.'` (your tests; no acceptance test is specific to this)
- Done when: each statistic matches values you computed by hand or with another tool; same seed, same interval.

## 6. Reports and metadata
- Goal: JSON and Markdown reports (SPEC §8, §10).
- Lessons: L03, L04 (`to_text`), core L13, L01 (golden tests). Files: `src/report.*`.
- Run: `cmake --build --preset debug && ctest --preset debug -R '^run\.(exact|two|units|wall|warmup|env|argv|large|relative|metadata)'` (10 tests)
- Done when: 10 pass. Escape strings, keep output valid UTF-8 even if a child prints junk, keep all the
  digits of numbers, and use an ISO-8601 UTC time ending in `Z`.
- No lesson covers checking UTF-8: read RFC 3629, and replace invalid bytes before writing JSON.

## 7. Failures
- Goal: the error codes of SPEC §5.5; continue with the next case; exit 3.
- Lessons: L05, core L07. Files: runner, report.
- Run: `cmake --build --preset debug && ctest --preset debug -R '^run\.(failure|continue)'` (6 tests)
- Done when: 6 pass and no child process survives a run.

## 8. Baselines
- Goal: `record`, and strict loading of a baseline before any case runs (SPEC §6).
- Lessons: L03 (safe writing), L04. Files: `src/baseline.*`.
- Run: `cmake --build --preset debug && ctest --preset debug -R '^record\.(success|failure)|^compare\.baseline_(missing|invalid|schema|zero)'` (6 tests)
- Done when: 6 pass and a failed or interrupted `record` cannot leave a damaged baseline.
- L03 only introduces `fs::rename`: keep the temporary file in the baseline's own folder (a rename
  cannot cross filesystems), check that writing succeeded, and delete the temporary if it did not.

## 9. Comparison and the gate
- Goal: effect, Cliff's delta, a two-sided test, the decision rule, exit 0/1/3 (SPEC §7).
- Lessons: L06 (the statistics summary and exercise 6). It only sketches the tests: read up on
  Mann-Whitney U or Welch's t before implementing one.
- Files: `src/compare.*`, `src/stats.*`.
- Run: `cmake --build --preset debug && ctest --preset debug -R '^compare\.(regression|improvement|no_change|min_effect|alpha|insufficient|baseline_extra|failure)|^record\.roundtrip'` (10 tests)
- Done when: 10 pass and the test has unit tests with independently computed p-values.

## 10. In-process mode
- Goal: a registry of callables, a demo workload, isolation, throwing callables (SPEC §5.6).
- Lessons: L04 (a table of `std::function`), L06 (`Stopwatch`), core L10, L11. Files: `src/workloads.*`.
- Run: `cmake --build --preset debug && ctest --preset debug -R '^unit\.|^inprocess\.'`
- Done when: your tests cover warmup, repetitions, isolation and `callable_threw`.

## 11. Proof and polish
- Goal: the rest of SPEC §13: planted 10 % / 1 % demonstration, long fuzz run, sanitizers, clang-tidy,
  clang-format, CI, README with the `hyperfine` / Google Benchmark comparison.
- Lessons: L02, L07 (clang-format, clang-tidy, CI).
- Run: `cmake --preset asan && cmake --build --preset asan && ctest --preset asan` (all 55 plus yours)
- Done when: everything in `docs/assignment.pdf` "Acceptance criteria" holds. The `asan` preset stops at
  the first AddressSanitizer or UBSan error.
