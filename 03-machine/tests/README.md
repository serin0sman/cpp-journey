# tests/

The scaffold's acceptance tests are registered in CTest from the root `CMakeLists.txt`:

| Test | Label | What it runs |
|---|---|---|
| `scaffold_selftest` | `scaffold` | `tests/scaffold_selftest.cpp` — JSON, oracle, comparator, checker, statistics, thresholds config |
| `oracle_selfcheck` | `scaffold` | `minigemm_oracle_check --candidate oracle` — full edge-case matrix |
| `harness_selftest` | `scaffold` | `minigemm_bench --candidate oracle` at 64³ — harness smoke test and JSON report |
| `student_correctness` | `acceptance` | `minigemm_oracle_check --candidate student` — fails/pends until the adapter is implemented |

Add your own unit tests here (for example dispatch, scalar fallback, aliasing restrictions,
edge cases) and register them with `add_test` in `CMakeLists.txt`. The edge-case matrix and
tolerance live in `harness/thresholds.json`; the oracle is in `oracle/gemm_oracle.hpp`.

Run the scaffold health checks with `ctest --preset debug -L scaffold`; the full suite is
`ctest --preset debug` (one expected failure until the adapter is wired).
