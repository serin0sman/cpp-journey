# 02 · Tools lessons

Do these in order, then build the capstone following [STAGES.md](../docs/STAGES.md).

- [01. Testing and debugging](01-testing-and-debugging/README.md)
- [02. Sanitizers and fuzzing](02-sanitizers-and-fuzzing/README.md)
- [03. Command line and files](03-command-line-and-files/README.md)
- [04. Recursive parsing](04-recursive-parsing/README.md)
- [05. Processes](05-processes/README.md)
- [06. Measurement and statistics](06-measurement-and-statistics/README.md)
- [07. Project tooling](07-project-tooling/README.md): git, formatting, static analysis, CI

Lessons 01 to 06 each have a `README.md` to read, exercises to write or fix, and `tests.cpp` to check them. The tests fail until you do. Lesson 07 has no tests: you practise it on your own capstone (skim its git part before you start).

Run from this folder, replacing `01` with the lesson number:

```sh
cmake --preset debug
cmake --build --preset debug --target lesson01
ctest --preset debug -L L01
```

Other presets: `release`, `asan`, `tsan`.
