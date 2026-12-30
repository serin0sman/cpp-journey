# tests/

The acceptance suite. It is the win condition: read the failing test first, then
the contract in the matching header.

| File | Covers | Initial state |
|---|---|---|
| `test_dimensions.cpp` | Dimension algebra: composition, integer powers, aliases, names | passes (compile-time only) |
| `test_units.cpp` | Unit catalog/ratios, literals, `from`/`in`, conversion round-trips | catalog passes; literals/conversions fail with TODO |
| `test_quantity.cpp` | Value semantics, arithmetic, scalar ops, powers, comparisons, conversion rules | value/rep tests pass; operations fail with TODO |
| `test_parse.cpp` | Valid expressions, scaling, associativity, every `ParseErrorKind` with position + wording | all fail with TODO |
| `test_io.cpp` | `to_string`, `operator<<`, format → parse round-trips | all fail with TODO |
| `compile_fail/` | Incompatible operations that must not compile, plus diagnostic quality | 2 pass, 3 fail (see `compile_fail/README.md`) |

Catch2 v3.7.1 is fetched by CMake; each `TEST_CASE` becomes its own CTest test
through `catch_discover_tests`. Every test has a 120 s timeout.

## Running

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug --output-on-failure
```

Useful slices:

```sh
ctest --preset debug -E '^(compile_fail\.|consumer_example_builds$)' --output-on-failure   # Catch2 cases only
ctest --preset debug -R '^compile_fail\.' --output-on-failure   # compile-fail cases
ctest --preset debug -R '^consumer_example_builds$' --output-on-failure
```

The Catch2 test names come from the `TEST_CASE` strings, so `ctest -N --preset
debug` lists them. To run a single Catch2 case directly:

```sh
./build/debug/quantity_tests "parser reports malformed exponents"
```

## Changing tests

The tests are the spec. If you add behaviour (extra units, a new diagnostic
word, a parser edge case), add a test. If you intentionally change an existing
expectation, update the test and record why in `docs/decisions.md`. Do not skip
tests or weaken tolerances to get green.

## Notes for the student

- The compile-fail tests are part of the suite, not an optional extra; see
  `compile_fail/README.md` for the initial failures and how to add a case.
- `test_quantity.cpp` contains the commented-out R6 `constexpr` self-check:
  make it compile once the stubs become constexpr.
- `test_support` helpers are intentionally not used: each test file stays
  self-contained, and the small helpers (`caught_parse_error`, `contains`,
  `check_round_trip`) show exactly what is being asserted.
