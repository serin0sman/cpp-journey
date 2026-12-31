# 07. Project tooling
Book: not covered; see `git help <command>` and the clang-format, clang-tidy and GitHub Actions documentation · Builds on: core L01 and this module's L01 · Prepares: stage 11 (worth reading before stage 1)

No `tests.cpp` here: you practise on your own capstone, and each exercise says when you are done.

## Coming from other languages
- Formatting and linting are separate programs that you choose and configure.
- `clang-tidy` must see the compiler's flags. It reads them from `compile_commands.json`, which CMake
  writes into the build folder (the capstone's `CMakeLists.txt` turns that on).
- Another compiler can reject what yours accepts. CI tells you early.
- Build output is large and machine-specific: it never goes into git.

## git
```sh
git status                        # what changed, what is untracked
git diff                          # not yet staged; --staged shows what will be committed
git add src/greet.cpp             # choose what goes in
git commit -m "greet: accept an empty name"
git log --oneline --graph
git switch -c try-colours         # new branch;  git switch -  goes back
git merge try-colours
git tag -a v0.1 -m "first usable version"
git restore src/greet.cpp         # DISCARDS the unstaged changes in that file
git check-ignore -v build/x.o     # which .gitignore line hides this file
```
`.gitignore` lines are patterns: `build/` (a folder at any depth), `/out/` (only next to this file),
`*.log`, `!keep.log` (an exception). They do not affect files that are already committed.

## clang-format and clang-tidy
Each reads a settings file from the source file's folder or any folder above it.
```yaml
# .clang-format
BasedOnStyle: LLVM
IndentWidth: 4
ColumnLimit: 100
```
```yaml
# .clang-tidy: bugs and risky habits that the compiler accepts
Checks: '-*,bugprone-*,performance-*,modernize-*,-modernize-use-trailing-return-type'
WarningsAsErrors: '*'
HeaderFilterRegex: '(src|include)/'
```
```sh
clang-format -i src/*.cpp                     # rewrite in place
clang-format --dry-run --Werror src/*.cpp     # only complain
cmake --preset debug && clang-tidy -p build/debug src/*.cpp
```
For a finding you reject, write `// NOLINT(check-name)` with the reason, or switch the check off.

## GitHub Actions
YAML files in `.github/workflows/` at the **top** of the repository, run on GitHub's machines:
```yaml
name: greet
on: [push, pull_request]
jobs:
  build:
    runs-on: ubuntu-latest
    strategy:
      fail-fast: false
      matrix:
        type: [Debug, Release]          # one job per value
    defaults:
      run:
        working-directory: greet        # where this project's CMakeLists.txt is
    steps:
      - uses: actions/checkout@v7
      - run: sudo apt-get update && sudo apt-get install -y ninja-build
      - run: cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=${{ matrix.type }}
      - run: cmake --build build
      - run: ctest --test-dir build --output-on-failure
```
A step that exits non-zero fails its job; open the job to read the log.

## Exercises
1. Commit in small steps as you work. Done when `git status` is clean and `git log --oneline` reads as a
   list of decisions.
2. Do one capstone stage on a branch, merge it and tag it. Done when `git tag` lists it.
3. Explain each line of `02-tools/.gitignore` using `git check-ignore -v`. Done when `git status` shows
   no build output or trial reports.
4. Add `02-tools/.clang-format` and format your code in a commit of its own. Done when the
   `--dry-run` command is silent.
5. Add `02-tools/.clang-tidy`. Fix or justify every finding. Done when the command exits 0.
6. If the repository is on GitHub: write a workflow with a matrix over this module's presets, plus the
   format and tidy checks. Assert no timings. Done when a broken commit turns it red and the fix green.

## Check yourself
1. Why format in a commit that changes nothing else?
2. You added a file to `.gitignore` and git still reports changes to it. Why?
3. Name two reasons a build can pass on your machine and fail in CI.
