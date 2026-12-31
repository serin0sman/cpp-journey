# 03. Command line and files
Book: A Tour of C++ (3rd ed) §11.7, §11.9, §16.2, §16.8 · Builds on: core L07, L13 · Prepares: benchlab's CLI, exit codes, config/report files, metadata

## Coming from other languages
- No `argparse`. You get `argc` and `argv`: C strings, `argv[0]` is the program.
- A stream that fails to open or write stays silent. Test it with `if (!out)`; writes can fail as late as close.
- Opening a *directory* for reading can "succeed"; the read is what fails.
- `std::getenv` returns `nullptr` when unset, and building a `std::string` from it is undefined behaviour.
- `>>` skips whitespace and `getline` eats the `\n`; text mode translates line ends on some systems (not
  Linux). For exact content open with `std::ios::binary` and do not use either.
- `<cctype>` functions need an `unsigned char` (core L13): a byte above 127 is negative in a `char` here,
  and passing that is undefined behaviour.

## Syntax you need
```cpp
int main(int argc, char** argv) {
    const std::vector<std::string_view> words(argv + 1, argv + argc);
    return 3;                                  // the exit status; std::cerr is stderr
}
if (const char* home = std::getenv("HOME")) { use(home); }       // <cstdlib>

std::ifstream in(path, std::ios::binary);      // <fstream>
std::ostringstream all;  all << in.rdbuf();    // <sstream>: all at once; an empty file sets all's failbit
std::ofstream log(path, std::ios::app);        // append; the default truncates
log << "x\n";  log.close();  if (!log) { /* failed */ }
std::error_code why(errno, std::generic_category());  why.message();   // right after the failure

namespace fs = std::filesystem;
fs::path p("a/b.tar.gz");                      // p / "c", p.parent_path(), p.stem(), p.extension()
p.replace_extension(".bak");  p.is_absolute();  fs::is_directory(p);  fs::rename(from, to);
for (const fs::directory_entry& e : fs::recursive_directory_iterator(root)) { e.is_regular_file(); }

using namespace std::chrono;                   // <chrono>, <format>
auto now = floor<seconds>(system_clock::now());          // UTC wall clock
std::format("{:%d.%m.%Y %H:%M}", now);         // std::format("{}", 0.1) keeps full precision
```
Logical CPUs (hardware threads, not physical cores; 0 if unknown): `std::thread::hardware_concurrency()`
(`<thread>`).

## Exercises
Together they make `tally`, a small `wc`. Contracts are in `exercises.hpp`.

1. `parse_tally_args`: `std::from_chars` (core L13); the whole value must be consumed.
2. `pick_setting`: environment variables and `std::optional`.
3. `count_file`: binary input, and a `FileError` with path and reason (core L07).
4. `count_sidecar`, `text_files`: `std::filesystem`. Directory order is unspecified.
5. `journal_stamp`, `append_journal`: chrono formatting, checked output.
6. `run_tally`: put them together. Streams are passed in, so tests can read them.

## Run
From `02-tools/lessons`:
```sh
cmake --preset debug && cmake --build --preset debug --target lesson03 && ctest --preset debug -L L03
```

## Check yourself
1. Why should results and error messages go to different streams?
2. `if (argv[1] == "--help")` compiles. Why is it never what you meant?
3. Why write a file under a temporary name and then `fs::rename` it?
