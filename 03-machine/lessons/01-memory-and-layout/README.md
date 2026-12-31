# 01. Memory and layout

Book: A Tour of C++ (3rd ed) §1.7, §1.9, §6.3, §15.2.2 · Builds on: 01-core L03, L06, L08, L10 · Prepares: matrix buffers and views (stages 1-4)

## Coming from other languages
- A "2D array" is best held as **one flat block**, row after row (row-major).
  `std::vector<std::vector<T>>` is many blocks scattered over the heap.
- The CPU moves memory in **cache lines** (64 bytes here). Walking forward is cheap;
  jumping a whole row ahead on every step is not, although both loops are O(n).
- Structs have **padding**: the order of members changes `sizeof`.
- A view (pointer, `std::span`) owns nothing. It dangles when the owner dies
  or a `vector` reallocates.
- Memory from the aligned `::operator new` must be freed with the **matching aligned**
  `::operator delete`; the plain one is undefined behaviour. (A `new`/`delete` expression on an
  `alignas` type picks the aligned forms itself.)
- `operator new` returns raw bytes (`void*`) holding **no objects** yet, so their values are
  garbage until you construct them.

## Syntax you need
```cpp
auto where = reinterpret_cast<std::uintptr_t>(&object);      // address as a number (<cstdint>)

struct alignas(32) Pixel8 { float channel[8]; };             // alignof(Pixel8) == 32

void* raw = ::operator new(128, std::align_val_t{32});       // <new>; memory is uninitialised
short* shorts = static_cast<short*>(raw);                    // void* -> T* needs a cast
std::uninitialized_fill_n(shorts, 64, short{-1});            // <memory>: the objects start here
::operator delete(raw, std::align_val_t{32});                // same alignment to free it

struct FileCloser { void operator()(std::FILE* f) const noexcept { std::fclose(f); } };
std::unique_ptr<std::FILE, FileCloser> log{std::fopen("log.txt", "w")};  // custom deleter

struct PoolReturn { int pool{}; void operator()(Widget* w) const noexcept; };   // deleter with state
std::unique_ptr<Widget, PoolReturn> held{widget, PoolReturn{7}};  // state goes in with the pointer

std::span<double> tail = all.subspan(4, 8);                  // 8 elements from index 4, no copy
```

## Exercises
1. `is_aligned`, `cache_line_of` (`exercises.cpp`): treat an address as a number.
   Lines are numbered `address / line_size`.
2. `Sample`, `Tally` (`exercises.hpp`): reorder members to remove padding; make each
   `Tally` start on its own cache line.
3. `AlignedDelete`, `make_aligned<T>`: RAII for aligned memory, rule of zero (uses 01-L08),
   for numeric `T`. Use the aligned `::operator new` / `::operator delete`; elements start at
   zero (see `std::uninitialized_value_construct_n`). The deleter needs the alignment too.
4. `GridView`: a non-owning row-major view with a **stride** (elements from one row
   start to the next). `block()` returns a smaller view of the same memory. Bad shapes
   throw `std::invalid_argument`, bad indexes and blocks `std::out_of_range` (uses 01-L07).
5. `column_sums`: one `long` per column, reading every element exactly once **in the
   order it sits in memory** (the test watches the order).

## Run
From `03-machine/lessons`:
```sh
cmake --preset debug && cmake --build --preset debug --target lesson01 && ctest --preset debug -L L01
```
The `asan` preset also checks for leaks and out-of-bounds access.

## Check yourself
1. Why does `GridView` need a stride when it already knows `cols`?
2. What does `alignas(64)` cost if you have a million small objects?
3. Which of your types would dangle if the vector behind it grew?
