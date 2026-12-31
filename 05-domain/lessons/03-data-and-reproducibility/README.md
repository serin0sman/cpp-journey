# 03. Data and reproducibility

**Book:** read *A Tour of C++* (3rd ed.) §11.6, §11.9, §17.5 first. The lesson adds what you need beyond it.
Book: A Tour of C++ (3rd ed) §11.3, §11.5, §11.7, §17.5 · Builds on: 01-core L07, L13, 02-tools L03, L06 · Prepares: stage 6

## Coming from other languages
- There is no CSV module. You split lines and parse fields yourself.
- `<<` prints only 6 significant digits of a `double` by default: the value does not survive a round trip.
- `std::from_chars` may stop early. Check both the error code and that it consumed the whole field.
- A `std::mt19937_64` seeded the same way gives the same raw numbers everywhere. The standard
  *distributions* may differ between standard libraries.
- **Struct of arrays** (one vector per field) keeps each field contiguous; **array of structs** keeps
  each record together. Which is faster depends on what a loop touches.
- A run is reproducible when its manifest records inputs, parameters, seed, code version and command.

## Syntax you need
```cpp
std::istringstream in{text};                    // <sstream>; take std::istream& in your functions
for (std::string line; std::getline(in, line); ) { }
char buf[64];       // the shortest form of a double needs at most 24 characters
auto [end, ec] = std::to_chars(buf, buf + sizeof buf, ratio);   // <charconv>, shortest exact form
// the text is [buf, end), with no '\0'; a too-small buffer gives ec == std::errc::value_too_large
out << std::setprecision(std::numeric_limits<float>::max_digits10);   // <iomanip>, <limits>
std::mt19937_64 dice{42};                        // <random>
std::uniform_int_distribution<int> face{1, 6};   int roll = face(dice);
```

## Exercises (declarations in `exercises.hpp`, definitions in `exercises.cpp`)
1. `to_columns` / `to_rows`: array of structs and struct of arrays.
2. `format_double`: text that reads back as exactly the same value.
3. `write_csv` / `read_csv`: streams, `from_chars`, an exception carrying a line number.
4. `write_manifest` / `read_manifest`: `std::map` and line-based text.
5. `noise` / `noise_from_manifest`: a seeded engine, and replaying a run from its record.

## Run
From `05-domain/lessons`:
```sh
cmake --preset debug && cmake --build --preset debug --target lesson03 && ctest --preset debug -L L03
```

## Check yourself
1. How many significant digits guarantee a `double` round trip?
2. What would you record besides the seed to reproduce a result next year?
3. For a loop that reads only one field, which layout uses the cache better, and why?
