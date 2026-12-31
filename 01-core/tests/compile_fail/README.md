# Compile-fail tests

Small translation units that **must not compile**. They are the compile-time
half of the acceptance suite: `tests/` checks what valid code does, and this
directory checks what invalid code must be rejected and how clearly.

## How it runs

`run_compile_fail.py` compiles each `.cpp` with the project's compiler
(`-std=c++20 -fsyntax-only -I include`, no linking) and asserts:

1. the compiler exits non-zero — the translation unit is rejected;
2. the combined diagnostic contains every `expect_all` substring from
   `cases.json`, and at least one `expect_any` substring.

`expect_all` names the units/dimensions the message must mention;
`expect_any` requires wording that explains the incompatibility (for example
"different dimensions" or "cannot add"). That is requirement R3: a rejection must
be legible in terms of the units involved.

A bare `Length` in `expect_all` would prove nothing, because every dimension type
spells all seven exponents (`LengthExp<0>` included). The dimension cases
therefore ask for `LengthExp<1>` and/or `TimeExp<1>`, which only show up when
that dimension really is in the diagnostic. Do the same in cases you add.

CTest registers one test per case (`compile_fail.<name>`). Run them with:

```sh
ctest --preset debug -R '^compile_fail\.' --output-on-failure
```

or directly, one case or all of them:

```sh
python3 tests/compile_fail/run_compile_fail.py --cxx g++ --include include
python3 tests/compile_fail/run_compile_fail.py --cxx g++ --include include --case add_length_and_time
python3 tests/compile_fail/run_compile_fail.py --cxx g++ --include include --verbose
```

The runner uses only the Python standard library. It forces `LC_ALL=C` and
disables diagnostics colour so substring checks are stable.

## Initial state (what you must fix)

The scaffold deliberately leaves the compatibility checks out of the operators
and conversions, so `1.0_m + 2.0_s` currently *compiles*. At the start:

| Case | Initial result | Why |
|---|---|---|
| `add_length_and_time` | **FAIL** (compiled) | `operator+` is unconstrained; add the same-dimension check |
| `compare_length_and_time` | **FAIL** (compiled) | `operator<=>` is unconstrained; add the same-dimension check |
| `conversion_to_wrong_unit` | **FAIL** (compiled) | `in<Unit>` does not check `Unit::dimension` yet |
| `implicit_dimension_conversion` | PASS | `Quantity` has no cross-dimension constructor |
| `implicit_lossy_conversion` | PASS | the representation constructor is `explicit` |

When a case fails with "the translation unit COMPILED", look at the TODO in
the matching operator/function in `include/quantity/quantity.hpp`; the
suggested `static_assert` wording satisfies the patterns in `cases.json`.
When a case fails because "the diagnostic is missing the expected wording",
the rejection works but the error is not legible enough — improve the message.

## Adding your own cases (R8)

1. Add `tests/compile_fail/my_case.cpp` with a `main()` that performs the
   invalid operation (include `<quantity/units.hpp>`; use `(1.0_m).in<...>()`
   with parentheses — a UDL binds tightly).
2. Add an entry to `cases.json` with `name`, `source`, `description`, and the
   `expect_all` / `expect_any` patterns you require. Use the same `Name` as the
   file stem.
3. Re-run `cmake --preset debug` so CMake picks up the new `.cpp` (it globs
   `*.cpp`), then run `ctest --preset debug -R '^compile_fail\.'`.

If you intentionally change the wording of a diagnostic, update `cases.json`
and record the decision in `docs/decisions.md`; the tests are the spec, so
changing them is a design decision.
