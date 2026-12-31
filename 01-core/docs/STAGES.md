# Stages: `quantity`

Do the [lessons](../lessons/) first, then these stages in order. Each stage relies on
the ones before it and has its own CTest label.

Run everything from `01-core/`. Configure once, then build before every test run:

```sh
cmake --preset debug
cmake --build --preset debug && ctest --preset debug -L stage1
```

A stage is finished when its label is green **and the earlier labels still are**.
The build must stay free of warnings. Find the marked spots with:

```sh
grep -rn 'YOUR TASK' include src examples
```

## Save your work with git
Run `git status` first. Only if it says "not a git repository", run `git init` once at
the top of the project (never in `01-core/` if a folder above is already a repository).

Each time a stage is green, from `01-core/`:
```sh
git status                                   # what changed, including new files
git diff                                     # read your changes before saving them
git add include src                          # the files that belong to this step
git commit -m "stage 1: unit conversions"
```
`git diff` leaves out brand-new files, so check `git status` too. Build output is
ignored. Commit your lesson exercises the same way, one lesson at a time.

## Stage 0: get your bearings
- **Goal:** build the scaffold and read the headers and tests. Change nothing.
- **Revisit:** L01 (build, link, run tests), L05 (classes).
- **Files:** none. Read `include/quantity/` and `tests/`.
- **Test:** `ctest --preset debug -L stage0`
- **Done when:** 8 of 8 are green and you can say why each of the other 24 is red.

## Stage 1: unit conversions, `from<Unit>` and `in<Unit>`
- **Goal:** scale into and out of SI, and reject a unit of the wrong dimension.
  This comes first because every literal calls `from<Unit>`.
- **Revisit:** L10 (member templates), L12 (`std::ratio`, `static_assert`,
  `std::is_same_v`, `constexpr`), L02 (`static_cast`).
- **Files:** `include/quantity/quantity.hpp`
- **Test:** `ctest --preset debug -L stage1`
- **Done when:** 2 of 2 are green. One other `from`/`in` test also uses literals, so
  it is in stage 2.

## Stage 2: literals
- **Goal:** all 24 `operator""_*`, usable at compile time.
- **Revisit:** L06 (user-defined literals), L12 (`constexpr`).
- **Files:** `include/quantity/units.hpp`
- **Test:** `ctest --preset debug -L stage2`
- **Done when:** 2 of 2 are green.

## Stage 3: arithmetic
- **Goal:** `+`, `-`, unary `-`, `*`, `/`, the scalar forms, `+=`, `-=`.
- **Revisit:** L06 (operator overloading), L10 (deduction with several template
  parameters), L03 (reference parameters), L09 (cheap value types).
- **Files:** `include/quantity/quantity.hpp`
- **Test:** `ctest --preset debug -L stage3`
- **Done when:** 4 of 4 are green.

## Stage 4: powers and comparisons
- **Goal:** `pow<N>`, `==` and `<=>`.
- **Revisit:** L10 (non-type template parameters), L06 (`==`, `<=>`), L12
  (`constexpr` functions, `if constexpr`).
- **Files:** `include/quantity/quantity.hpp`
- **Test:** `ctest --preset debug -L stage4`
- **Done when:** 2 of 2 are green.

## Stage 5: wrong code must not compile
- **Goal:** adding, subtracting or comparing different dimensions is rejected with a
  message a person can act on.
- **Revisit:** L12 (`static_assert` messages, `requires` and concepts), L07.
- **Files:** `include/quantity/quantity.hpp`
- **Test:** `ctest --preset debug -L stage5`
- **Done when:** 2 of 2 are green and you have read one of the errors yourself:
  ```sh
  python3 tests/compile_fail/run_compile_fail.py --cxx g++ --include include \
      --case add_length_and_time --verbose
  ```
  Keep that output for the README's error-message walkthrough.

## Stage 6: formatting, `to_string`
- **Goal:** the canonical text form described at the top of `io.hpp`.
- **Revisit:** L13 (`std::ostringstream`), L04 (`std::string`).
- **Files:** `include/quantity/io.hpp`
- **Test:** `ctest --preset debug -L stage6`
- **Done when:** 2 of 2 are green.

## Stage 7: parser, valid input
- **Goal:** `detail::parse_text` handles every well-formed input in the grammar at
  the top of `parse.hpp`.
- **Revisit:** L13 (`string_view` scanning, `std::from_chars`), L11 (searching a table
  with a lambda), L04 (`std::array`).
- **Watch out:** `std::from_chars` rejects a leading `+`, for `double` and `int`
  alike. The grammar allows one on the number and on an exponent.
- **Files:** `src/parse.cpp`
- **Test:** `ctest --preset debug -L stage7`
- **Done when:** 6 of 6 are green, including the format-then-parse round trip.

## Stage 8: parser, errors
- **Goal:** every bad input throws `ParseError` with the documented kind, position and
  wording.
- **Revisit:** L07 (exceptions that carry data), L13 (reporting positions).
- **Files:** `src/parse.cpp`
- **Test:** `ctest --preset debug -L stage8`
- **Done when:** 4 of 4 are green and stage 7 still is.

## Stage 9: the consumer program
- **Goal:** use your library as an outside project would: compute the Hubble time.
- **Revisit:** L01 (targets and linking), L13.
- **Files:** `examples/hubble.cpp`
- **Test:** `ctest --preset debug -L stage9`. It only checks that the example
  **builds** against the installed package, so it is green from the start. The real
  check is running it:
  ```sh
  cmake --install build/debug --prefix build/install
  cmake -S examples -B build/examples -G Ninja -DCMAKE_PREFIX_PATH="$PWD/build/install"
  cmake --build build/examples && ./build/examples/hubble
  ```
- **Done when:** the output matches the comment at the top of `hubble.cpp`
  (about 13.97 Gyr).

## Finish line
No label: this is the whole suite plus the parts no test can check for you.

- **Revisit:** L08 (rule of zero), L09, L12.
- Uncomment the `constexpr` self-check in `tests/test_quantity.cpp` and make it compile.
- Add at least one compile-fail case of your own (`tests/compile_fail/README.md` shows
  how) and tests for anything you added.
- Fill in `docs/decisions.md` and the README's error-message walkthrough.
- Check line coverage (90%+ of the code you wrote).
- Run the full suite under every preset:
  ```sh
  for p in debug release asan tsan; do
    cmake --preset $p && cmake --build --preset $p && ctest --preset $p || break
  done
  ```
- **Done when:** every box in the README's "Definition of done" is ticked.
