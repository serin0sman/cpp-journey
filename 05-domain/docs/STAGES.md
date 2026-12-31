# nbody stages

Do the four `../lessons/` first, then these in order. The full brief is `assignment.pdf`.
There is no scaffold, so you write the build and the tests. To make the commands below work:
name each `TEST_CASE` with its stage prefix (`"s2: ..."`), register tests with `catch_discover_tests`,
and define `debug` and `release` presets that build into `build/debug` and `build/release`.

Run from `05-domain`. Build first: `cmake --preset debug && cmake --build --preset debug`.
`T N` below means `ctest --test-dir build/debug -R '^sN:' --no-tests=error --output-on-failure`.

| # | Goal | Revisit | Files | Test | Done when |
|---|------|---------|-------|------|-----------|
| 1 | Build skeleton, particle state, units, G | 01-core L01, L05, L06; 02-tools L01 | `CMakeLists.txt`, `CMakePresets.json`, `include/nbody/`, `tests/` | `T 1` | warning-free build; state tests pass; units written down |
| 2 | Direct O(N²) forces with a softening policy | L01, L02 primer | `include/nbody/`, `src/`, `tests/` | `T 2` | pair forces match hand values; N = 0, 1 and coincident bodies give no NaN |
| 3 | Kinetic, potential, momentum, angular momentum | L01, L02 primer | same | `T 3` | each diagnostic matches a case worked by hand |
| 4 | Leapfrog integrator, two-body validation | L02 | same | `T 4` | orbit agrees with the analytic solution within a tolerance you justify; momentum conserved |
| 5 | Convergence order and energy drift study | L01, L02; 02-tools L06 | `tests/`, a scripted study target | `T 5` | fitted order about 2; energy error scales about as dt² |
| 6 | Initial conditions, trajectories, CLI, manifest | L03; 01-core L13; 02-tools L03 | `src/`, `include/nbody/`, `tests/` | `T 6` | bad input gives a clear error; rerun from manifest gives identical output |
| 7 | OpenMP forces, deterministic | L04; 04-concurrency L01, L05 | `src/`, `CMakeLists.txt`, `tests/` | `T 7` | same results for 1–16 threads; earlier stages still pass |
| 8 | Scaling and flop rate | L04; 03-machine L02, L05 | `benchmarks/` | `cmake --preset release && cmake --build --preset release`, then your benchmark program | 1–16 thread table, pinned, median of repeats; flop estimate compared with measurement |
| 9 | Report, CI, tidy | 02-tools L02 | report, `README.md`, CI file | `ctest --test-dir build/debug --no-tests=error --output-on-failure` | sanitizers and clang-tidy clean; CI green; a physicist can follow the report |

Validate (stages 1–6) before you optimise (7–8). Barnes–Hut is optional and only after all of it.

Stage 9: ThreadSanitizer reports false races with GCC's OpenMP runtime, and with OpenMP off there are no OpenMP threads to check. For TSan, build with `clang++ -fopenmp -fsanitize=thread` (LLVM's runtime and its Archer tool) and run with `TSAN_OPTIONS=ignore_noninstrumented_modules=1`. ASan and UBSan must be clean with OpenMP on.
