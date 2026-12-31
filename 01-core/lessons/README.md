# 01 · Core lessons

Do these in order, then build the capstone following [STAGES.md](../docs/STAGES.md).

- [01. Build and link](01-build-and-link/README.md)
- [02. Types and values](02-types-and-values/README.md)
- [03. References and pointers](03-references-and-pointers/README.md)
- [04. Containers and strings](04-containers-and-strings/README.md)
- [05. Classes](05-classes/README.md)
- [06. Operators and literals](06-operators-and-literals/README.md)
- [07. Errors](07-errors/README.md)
- [08. Ownership and RAII](08-ownership-and-raii/README.md)
- [09. Copy and move](09-copy-and-move/README.md)
- [10. Templates](10-templates/README.md)
- [11. Lambdas and algorithms](11-lambdas-and-algorithms/README.md)
- [12. Compile time](12-compile-time/README.md)
- [13. Text parsing and formatting](13-text-parsing/README.md)

Each lesson has a `README.md` to read, exercises to write or fix, and `tests.cpp` to check them. The tests fail until you do.

Run from this folder, replacing `01` with the lesson number:

```sh
cmake --preset debug
cmake --build --preset debug --target lesson01
ctest --preset debug -L L01
```

Other presets: `release`, `asan`, `tsan`.
