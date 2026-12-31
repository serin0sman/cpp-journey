# 13. Text parsing and formatting
Book: A Tour of C++ (3rd ed) §10.3, §11.6, §11.7.3; cppreference "std::from_chars" · Builds on: L02, L04, L07 · Prepares: capstone stages 6, 7 and 8

## Coming from other languages
- There is no `int("12")`. `std::stoi` accepts leading spaces and trailing junk.
  `std::from_chars` is strict, does not throw and tells you where it stopped.
- `from_chars` rejects leading spaces and a leading `+`, but accepts a leading `-` for
  signed types. For `double` it also accepts `inf` and `nan`.
- `string_view` is a pointer and a length: cheap to slice, dangling if the string dies.
- `std::isspace`, `std::isdigit` and friends are undefined for negative `char` values.
  Cast to `unsigned char` first.
- `find` returns `npos` (a huge unsigned number) when there is nothing.
- `substr(pos)` throws if `pos > size()`.

## Syntax you need
```cpp
std::string_view v = "key=value";
auto eq = v.find('=');                       // an index, or std::string_view::npos
std::string_view key = v.substr(0, eq);
v.remove_prefix(1);                          // drop from the front; also remove_suffix

long long out = 0;                           // <charconv>
auto [ptr, ec] = std::from_chars(v.data(), v.data() + v.size(), out);
// ec == std::errc{} on success; std::errc::result_out_of_range if too big
// ptr points at the first character that was not read

std::ostringstream os;                       // <sstream>
os << "x=" << 2.50;                          // "x=2.5"
std::string text = os.str();
```

## Exercises (in `exercises.hpp` and `exercises.cpp`, easiest first)
**Write your code in `exercises.cpp`.** Each thing to write has a `YOUR TASK` comment above it
saying what to do. Go top to bottom. The whole lesson must compile before any test runs.
To run one exercise's tests after building: `./build/debug/lesson13 "[ex1]"`.

1. `trim`: `string_view` in and out, no copies.
2. `parse_int`: `std::from_chars`, and the whole text must be used.
3. `split`: `find` and `substr`.
4. `format_readings`: `std::ostringstream` with its default number format.
5. `format_duration`: build text from a number.
6. `parse_duration`: scan groups, report **where** the input is wrong (L07) and never
   overflow an `int` (L02).

## Run
From `01-core/lessons`:
```sh
cmake --preset debug && cmake --build --preset debug --target lesson13 && ctest --preset debug -L L13
```

## Check yourself
1. Why is returning a `string_view` into a local `std::string` a bug?
2. `from_chars` reported success. Did it read the whole input? How do you know?
3. What does default stream formatting print for `3.0`, `1.0 / 3` and `1e21`?
