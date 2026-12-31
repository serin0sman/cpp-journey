# CORE — `quantity`

*Capstone: compile-time SI units & dimensional analysis · scaffold level 1 (guided) · status: **active** — Level 1 guided scaffold*

**Sequence:** Module 01 of 06 — cumulative start: assumes module 01 only (the from-scratch entry point; this module carries the guided scaffold).

**Assignment sheet:** [docs/assignment.pdf](docs/assignment.pdf)

> **Driving question:** Can I make physical units part of the type system — so `3.0_m / 2.0_s` is a velocity, adding a length to it is a compile error with a readable message, and valid code pays zero runtime cost?

## How to work through this module

**Step 1: lessons.** Work through [`lessons/`](lessons/) in order (01 to 13). Each one is a short read plus small exercises that teach the C++ this capstone needs, on problems that are smaller cousins of it.

**Step 2: capstone.** Then build `quantity` one stage at a time with [`docs/STAGES.md`](docs/STAGES.md). Each stage lists the lessons to revisit and the command that runs its tests, for example `ctest --preset debug -L stage1`.

## About the capstone

This repo is the first level of the scaffold ladder (1 guided → 2 spec'd → 3 oracle → 4 contract → 5 free). Like a university assignment, you get the skeleton, behaviour contracts, build presets and a **failing acceptance suite** (your autograder). You write the implementation. Later capstones get less scaffolding and more design freedom.

## What is already here

| Path | What it is | State |
|---|---|---|
| `lessons/` | Short lessons with exercises; a separate CMake project from the capstone | yours to work through first |
| `docs/STAGES.md` | The capstone split into ordered stages, with one CTest label each (`cmake/stage_labels.cmake`) | follow it |
| `include/quantity/dimensions.hpp` | Type-level dimension algebra: named exponent tags, `Dimensions`, `*`, `/`, integer `pow`, base + derived dimensions, `dimension_name`, `dimension_exponents` | provided — study it, extend the alias list if needed |
| `include/quantity/quantity.hpp` | `Quantity<Dim, Rep>`: storage, constructors, `value()`, and the full API surface (`from`/`in`, arithmetic, scalar ops, comparisons, compound assignment, `pow`) with contracts | **TODO**: bodies and compatibility checks |
| `include/quantity/units.hpp` | 24 unit tags (`Meter`, `Kilometer`, `Kilogram`, …) with `dimension` / `ratio` / `symbol`, `unit_info`, `kUnitCatalog`, and 24 literal stubs | unit data provided; **TODO**: the literals |
| `include/quantity/parse.hpp` | Grammar and error-policy contract, `ParseError` (kind + position), `parse_quantity<Dim>` with the dimension check | contract + API provided; parser is **TODO** in `src/parse.cpp` |
| `include/quantity/io.hpp` | Canonical output format contract, `to_string`, `operator<<` | format helper provided; `to_string` is **TODO** |
| `src/parse.cpp` | `quantity::detail::parse_text` | **TODO** |
| `src/io.cpp` | `quantity::detail::unit_expression` (canonical SI unit expression) | provided |
| `tests/test_*.cpp` | Catch2 acceptance suite (26 cases): dimensions, units/literals/conversions, quantity semantics, parser, formatting | the spec — 21 fail initially |
| `tests/compile_fail/` | 5 translation units that must be rejected, `run_compile_fail.py`, `cases.json` (failure + diagnostic wording), README | 3 fail initially |
| `tests/run_consumer_test.py` | Installs the build and builds `examples/` against the installed package | passes from the start |
| `examples/` | Standalone consumer project: `hubble.cpp` + its own `CMakeLists.txt` using `find_package(quantity CONFIG REQUIRED)` | starter — formula steps TODO |
| `CMakeLists.txt`, `CMakePresets.json`, `cmake/quantityConfig.cmake.in` | Four targets (`dimensions` → `units` → `io` → consumer-facing `quantity`), presets, install/export | provided |
| `docs/decisions.md` | Prompt sheet to fill in as you design | yours |
| `benchmarks/README.md` | Zero-cost check ideas (stretch, not scaffolded) | — |

## Initial expected state

`cmake --build --preset debug` succeeds with **zero warnings** in our code. `ctest --preset debug --output-on-failure` runs **32 tests: 24 fail, 8 pass**. That is the assignment, not a broken scaffold:

- **5 Catch2 cases pass**: dimension algebra (compile-time only), unit catalog, construction/value access, copies/moves, explicit representation conversions.
- **21 Catch2 cases fail** with `std::logic_error("TODO: ...")` thrown by the literal, `Quantity`, parser or formatter stubs.
- **2 compile-fail cases pass** (`implicit_dimension_conversion`, `implicit_lossy_conversion`); **3 fail** because the scaffold's operators and `in<Unit>` are deliberately unconstrained, so `1.0_m + 2.0_s`, `1.0_m < 2.0_s` and `(1.0_m).in<Second>()` currently *compile*. The runner reports this as a missing constraint/static_assert.
- **`consumer_example_builds` passes**: install → configure → build of `examples/` against the installed package already works. Running `hubble` throws a TODO from the literal stubs until you implement them.

If you see any failure that is not one of these, treat it as a scaffold bug and report it rather than working around it.

## What you implement

Every function you must implement is marked with a `// YOUR TASK:` comment directly
above it. The comment says what to do, what to add inside the body, and which tests
check it. Find them all with:

```sh
grep -rn 'YOUR TASK' include src examples
```

The list is in the order to do it (see [docs/STAGES.md](docs/STAGES.md) for the stage-by-stage plan):

1. **Unit conversions** (`quantity.hpp`, stage 1): `Quantity::from<Unit>` and `Quantity::in<Unit>` — scale by `Unit::ratio` and reject a unit whose dimension is not `Dim` (the first compile-fail constraint). This comes before the literals because they call `from<Unit>`.
2. **Literals** (`units.hpp`, stage 2): all 24 `operator""_*` stubs become one-liners calling `Quantity<Dim>::from<Unit>(static_cast<double>(value))`.
3. **Quantity semantics** (`quantity.hpp`, stages 3 and 4): `+`, `-`, unary `-`, `*`, `/`, scalar `*` / `/` / scalar-divided-by-quantity, `+=`, `-=`, then `pow<N>`, `==`, `<=>` (which supplies `<`, `<=`, `>`, `>=`; `==` supplies `!=`).
4. **Constraints and diagnostics** (`quantity.hpp`, stage 5): add the same-dimension `static_assert`s to `+`, `-`, `+=`, `-=`, `==`, `<=>`, so the remaining failing compile-fail cases are rejected with an understandable message. Suggested wording is in the TODOs; `cases.json` is the exact spec.
5. **Formatter** (`io.hpp`, stage 6): implement `to_string` using `detail::unit_expression`; the canonical format is specified in `io.hpp`.
6. **Parser** (`src/parse.cpp`, stages 7 and 8): implement `detail::parse_text` against the grammar and error contract in `parse.hpp` — numbers, unit factors, `*` / `/` / implicit multiplication, signed integer exponents, scale factors, and every `ParseErrorKind` with its position and required wording.
7. **Consumer example** (`examples/hubble.cpp`, stage 9): compute `t_H = 1 / H0` as a quantity, print `H0` and `t_H` in SI base units and `t_H` in Gyr. The formula line for `H0` and the expected output are already there.
8. **Design record** (`docs/decisions.md`): fill in the choices you make (representation, canonical units, constraints vs concepts, error policy, grammar decisions, formatting, tests changed, diagnostics wording).
9. **R8 additions**: add tests for anything you add (units, diagnostics), add at least one compile-fail case of your own, and make the commented `constexpr` self-check in `tests/test_quantity.cpp` compile. See the assignment's definition of done for coverage (`90%+` of code you write).

## How the design fits together

- **Dimensions are types.** `Dimensions<L, M, T, I, Th, N, J>` carries integer exponents; the exponent wrappers are named (`LengthExp<1>`, `TimeExp<-1>`, …) so compiler diagnostics mention *Length* and *Time* instead of an anonymous integer tuple. Composition is in the type: `multiply_dimensions`, `divide_dimensions`, `dimension_power`, `inverse_dimension`.
- **Units are tags with a dimension, a `std::ratio` and a parser symbol.** They are not runtime objects. `Meter`, `Kilometer`, `Second`, `Newton`, … are declared in `units.hpp`; `kUnitCatalog` is the runtime view the parser and diagnostics use.
- **`Quantity<Dim, Rep>` stores one canonical SI value.** `1.0_km` and `1000.0_m` are the same type and the same value; a unit is only a construction/conversion convenience. That is why arithmetic is plain arithmetic on `Rep` and `sizeof(Quantity<Dim, Rep>) == sizeof(Rep)`.
- **Conversions are explicit.** `from<Unit>` / `in<Unit>` scale by `Unit::ratio`; changing the representation (`Quantity<Length, int> n{precise}`) is `explicit`, so narrowing never happens implicitly. Only copy/move of identical `Quantity` types is implicit.
- **Constraints are the type-level half of the spec.** The scaffold declares the operators without compatibility checks; `tests/compile_fail/` is what requires them. `static_assert` gives the message quality; a constrained overload is an acceptable implementation if it produces the required wording (see `cases.json`).
- **The parser checks dimensions at the boundary.** `parse_quantity<Dim>` parses at runtime, compares the parsed base-dimension exponents with `Dim`, and throws `ParseError{dimension_mismatch}` naming both dimensions. The parser itself never decides whether a dimension is "valid"; only whether it matches the caller's expected type.
- **Formatting is canonical SI.** `to_string` prints the value with a default `std::ostringstream` and appends the base-unit expression in the order kg, m, s, A, K, mol, cd (`kg*m/s^2`, `kg/m/s^2`, `s^-1`). The output re-parses — see the round-trip test.
- **Why the stubs are not `constexpr`.** A `constexpr` function that unconditionally throws can never be a constant expression, which is ill-formed (clang rejects it, gcc warns). The stubs throw without `constexpr`; once you implement an operation, mark it `constexpr` again where C++20 allows (R6, and the commented self-check in `tests/test_quantity.cpp`).

Two C++ details worth knowing up front:

- **Unit symbols are matched as the longest run of letters.** `ms` is millisecond; `m s` is metre × second. `kgm` is an unknown unit, not `kg * m`.
- **UDLs bind tightly to the number.** Write `(1.0_m).in<Meter>()`, not `1.0_m.in<Meter>()` — the latter is lexed as a numeric literal with the suffix `_m.in`. All tests use parentheses.

## Build and test

First configure downloads Catch2 v3.7.1 (a few MB, needs network once):

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug --output-on-failure
```

Other presets (all build the same tests; sanitizer presets add ASan+UBSan or TSan):

```sh
cmake --preset release && cmake --build --preset release && ctest --preset release --output-on-failure
cmake --preset asan    && cmake --build --preset asan    && ctest --preset asan    --output-on-failure
cmake --preset tsan    && cmake --build --preset tsan    && ctest --preset tsan    --output-on-failure
```

Useful slices:

```sh
ctest --preset debug -L stage1 --output-on-failure                  # one stage of docs/STAGES.md (stage0 ... stage9)
ctest --preset debug -E '^(compile_fail\.|consumer_example_builds$)' --output-on-failure   # the 26 Catch2 cases
ctest --preset debug -R '^compile_fail\.' --output-on-failure        # the 5 compile-fail cases
ctest --preset debug -R '^consumer_example_builds$' --output-on-failure
./build/debug/quantity_tests "parser reports malformed exponents"    # one Catch2 case directly
```

Compile-fail tests can also be run by hand (from `01-core/`):

```sh
python3 tests/compile_fail/run_compile_fail.py --cxx g++ --include include --verbose
python3 tests/compile_fail/run_compile_fail.py --cxx g++ --include include --case add_length_and_time
```

The consumer example can be installed and built by hand:

```sh
cmake --install build/debug --prefix build/install
cmake -S examples -B build/examples -G Ninja -DCMAKE_PREFIX_PATH="$PWD/build/install"
cmake --build build/examples
./build/examples/hubble
```

The consumer test does the same install/configure/build in a scratch directory under
`build/<preset>/consumer/` (it builds the example but does not run it). In VS Code, open
`01-core/` so CMake Tools and clangd see this `CMakeLists.txt`; `.clangd` points at
`build/debug/compile_commands.json`, so run `cmake --preset debug` once first.

## Rules of the assignment

1. **Write the implementation yourself.** Use docs and references for API knowledge, not full solutions. Once tests pass, use an assistant as a reviewer — not as the author.
2. **Read the failing test first**, then the contract in the header. The tests are the exact spec.
3. **Do not change tests to get green.** If you intentionally change an expectation, record what and why in `docs/decisions.md`. The compile-fail expectations in `cases.json` are part of the spec too: if you prefer different diagnostic wording, update `cases.json` and `decisions.md` together.
4. Get one test green at a time. Re-run the suite after every change.
5. No sleeps, no skipped tests, no `-Wno-*` to silence warnings in your code. (The one pre-existing suppression in `CMakeLists.txt` is a Clang-only workaround for Catch2's `__COUNTER__` macro, not for our code.)
6. Fill in `docs/decisions.md` as you go — especially the representation, constraint strategy, error policy and grammar.
7. If it passes in debug but fails in `release`, or only fails sometimes, it is a bug, not luck.
8. Keep the layering: `dimensions` → `units` → `io` (parse + format) → `quantity` consumer target. Do not make lower targets depend on higher ones.

### Hints (not solutions)

- **Literals:** after `from<Unit>` works, each literal is one line; see the comment at the top of the literal block in `units.hpp`.
- **`from` / `in`:** multiply before dividing (`value * num / den` for `from`, `value * den / num` for `in`) so common conversions such as 100 cm → 1 m are exact. Use `Unit::ratio::num` / `den` (they are `std::intmax_t`) cast to `Rep`.
- **Constraints:** the suggested `static_assert` messages in `quantity.hpp` satisfy `cases.json`. For `<=>`, remember it supplies `<`, `<=`, `>`, `>=`, while `==` supplies `!=`; both need the same-dimension check.
- **`pow`:** handle negative and zero exponents; the dimension comes from `dimension_power<D, N>` and the value is repeated multiplication/division. You may also implement exponentiation by squaring.
- **Parser:** scan and validate the number first (`std::from_chars` on a `double` is a good fit; note that it rejects a leading `+`, for `double` and `int` alike, while the grammar allows one on the number and on an exponent; also watch non-finite/overflow), then loop over factors tracking `std::array<int, 7>` exponents and a `double` scale. Match unit symbols as the longest letter run, look them up in `kUnitCatalog`, and throw `ParseError` with the documented kind, position and wording. `/` binds the next factor only. `parse_quantity<Dim>` already does the dimension check — do not duplicate it in `parse_text`.
- **`to_string`:** `std::ostringstream` with default formatting, then `detail::unit_expression(dimension_exponents<Dim>())` if non-empty. The helper is provided and shared with the parser diagnostics.
- **Diagnostics:** read `tests/compile_fail/cases.json` before writing the messages; the runner checks failure *and* wording. The named exponent tags (`LengthExp<1>`, `TimeExp<1>`) are what put dimension names into the trace.
- **Consumer:** `H0` is already built from units; `1.0 / h0` inverts the dimension to `Time`; `t_hubble.in<Year>() / 1.0e9` gives Gyr. Expected output is in the comment at the top of `hubble.cpp`.
- **Constexpr:** after the stubs are implemented, uncomment the `static_assert` block in `tests/test_quantity.cpp` and mark the functions `constexpr`; also make the literals `constexpr`.

## Definition of done (Level 1)

- [ ] All 26 Catch2 tests pass in `debug`
- [ ] All 5 compile-fail cases pass, including the diagnostic wording checks; at least one additional compile-fail case of your own is in `tests/compile_fail/`
- [ ] `consumer_example_builds` passes and `./build/examples/hubble` prints `H0`, `t_H` in seconds and `t_H ≈ 13.97 Gyr`
- [ ] All tests pass in `release`, `asan` (ASan + UBSan) and `tsan`
- [ ] Zero compiler warnings
- [ ] The `constexpr` self-check in `tests/test_quantity.cpp` compiles (commented today; move it out of the comment)
- [ ] 90%+ line coverage of the code you write; tests added for anything you add
- [ ] `docs/decisions.md` filled in
- [ ] README's error-message walkthrough filled in with two real diagnostics and how to read them

## Error-message walkthrough (your deliverable)

Replace this section with **two real diagnostics** you produced and how a reader should interpret them. Suggested pair:

1. A compile-fail diagnostic: `1.0_m + 2.0_s` — show the compiler output and explain where `Length` / `Time` appear, which constraint fired, and how the message could be improved.
2. A parser diagnostic: `parse_quantity<Velocity>("9.81 m/s^2")` — show the `ParseError` message and `kind()` / `position()`, and explain how the expected and parsed dimensions are reported.

The acceptance criteria require the README to show two real diagnostics with an explanation of how to read and fix them. Do not paste the scaffold's "TODO" exceptions as your final answer.

## Not scaffolded (stretch, you design these)

- **Zero-cost evidence:** a small assembly check or benchmark comparing quantity arithmetic with raw `double` arithmetic (`benchmarks/README.md` has ideas).
- **More of the unit system:** extra units, prefixes/literals, user-defined dimensions, a derived-unit display mode, or tests for them.
- **Alternative error policies:** compare `ParseError` with a `std::expected`-style result (out of scope for C++20 without a small helper); record the comparison in `decisions.md`.
- **`std::format` support**, CI config, clang-tidy/clang-format — Module 02 (TOOLS) formalises these; they are not needed for the Level 1 scaffold.
