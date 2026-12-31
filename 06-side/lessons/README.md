# 06 · Side lessons

Do these in order, then build the capstone following [STAGES.md](../docs/STAGES.md).

- [01. Sockets](01-sockets/README.md)
- [02. Incremental parsing](02-incremental-parsing/README.md)
- [03. Serving safely](03-serving-safely/README.md)

Each lesson has a `README.md` to read, exercises to write or fix, and `tests.cpp` to check them. The tests fail until you do.

Run from this folder, replacing `01` with the lesson number:

```sh
cmake --preset debug
cmake --build --preset debug --target lesson01
ctest --preset debug -L L01
```

Other presets: `release`, `asan`, `tsan`.
