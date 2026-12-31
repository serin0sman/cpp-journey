# 04. Containers and strings
Book: A Tour of C++ (3rd ed) §10.2, §10.3, §12.2, §12.5, §12.6, §13.2, §15.3.1, §15.4.2 · Builds on: L02, L03 · Prepares: stages 6 and 7 (formatting, parser)

## Coming from other languages
- Containers are values: assigning or passing by value copies every element. Pass `const T&`.
- `v[i]` is unchecked; out of range is undefined behaviour. `v.at(i)` throws instead.
- `map[key]` **inserts** a default value when the key is missing (so it is unavailable on a `const` map).
- Growing or shrinking a `vector` can invalidate every iterator, pointer and reference into it.
- `std::string_view` is a pointer plus a length. It owns nothing and dangles when the string dies.
- `"abc"` is not a `std::string`: `"a" + "b"` does not compile.
- A `std::string_view` does not turn into a `std::string` implicitly.

## Syntax you need
```cpp
std::vector<double> temps{19.5, 21.0};        // std::vector<int> zeros(5); is five zeros
temps.push_back(18.0);
for (const auto& t : temps) { /* read */ }    // for (auto& t : temps) may modify
std::array<int, 3> sizes{4, 8, 16};           // <array>: fixed length, part of the type

std::string s = "ferry";  s += 's';  s.size();  s.substr(1, 2);        // substr copies
std::string_view v = s;                       // no copy; v.substr is free
auto at = v.find('z');                        // an index, or std::string_view::npos (not found)
if (at != std::string_view::npos) { /* only now is `at` a position */ }
v.find_first_not_of('f');                     // same: may return npos
v.substr(1, 100);                             // a too-large count is clipped to the end;
                                              // a start beyond size() throws std::out_of_range
v.remove_prefix(2);                           // more than v.size() is undefined behaviour
std::string owned{v};                         // explicit copy

std::map<std::string, int> legs;              // keys stay sorted; O(log n) lookup (usually a tree)
// std::unordered_map: hash table, no key order; O(1) lookup on average, O(n) at worst
legs["ant"] = 6;
auto it = legs.find("cat");                   // iterator; legs.end() means absent
if (it != legs.end()) { it->second += 1; }    // it->first is the key
std::unordered_set<char> letters;             // <unordered_set>
bool is_new = letters.insert('a').second;

std::optional<double> reading;                // empty
reading = 2.5;  if (reading) { use(*reading); }  reading = std::nullopt;

auto pos = temps.begin();                     // iterator: *pos, ++pos, temps.end() is one past
pos = temps.erase(pos);                       // returns the iterator after the erased element
```

## Exercises (in `exercises.cpp`; the exact contracts are in `exercises.hpp`)
**Write your code in `exercises.cpp`.** Each thing to write has a `YOUR TASK` comment above it
saying what to do. Go top to bottom. The whole lesson must compile before any test runs.
To run one exercise's tests after building: `./build/debug/lesson04 "[ex1]"`.

1. `join`: range-`for` over strings.
2. `first_repeat`: a set from the standard library and `std::optional`.
3. `find_score`: map lookup with an iterator; mind the key type.
4. `remove_negatives`: change a vector while iterating over it (no lambdas needed yet).
5. `first_word`: `string_view` searching and slicing without copying.
6. `count_words`: a map built from views. Reuse `first_word`. Trace this first: with `text` equal to
   `"  ab cd"`, what is left after `text.remove_prefix(first_word(text).size())`? The word you get
   back does not say how many spaces came before it.

## Run
From `01-core/lessons`:
```sh
cmake --preset asan && cmake --build --preset asan --target lesson04 && ctest --preset asan -L L04
```

## Check yourself
1. `std::string_view name() { std::string s = "x"; return s; }` What is wrong?
2. Why might a reference to `v[0]` become invalid after `v.push_back(1)`?
3. When would you choose `std::map` over `std::unordered_map`?
