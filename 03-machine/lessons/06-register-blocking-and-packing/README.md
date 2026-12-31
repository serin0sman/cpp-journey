# 06. Register blocking and packing

Book: A Tour of C++ (3rd ed) §7.2-7.3 (templates; the techniques are not in the book) · Builds on: 01-core L11; 02-tools L03; L01, L04, L05 · Prepares: capstone stages 4-6

## The ideas
- **Register blocking.** Registers are the smallest, fastest "cache". If one pass of the inner
  loop produces several neighbouring outputs, a value they share is loaded once. Each output
  keeps its running total in a local variable and is stored once, at the end.
- A kernel that **adds to** its output can be run again on the next piece of a long sum:
  load the total, continue, store.
- **Packing.** A tile inside a big row-major array is not contiguous: its rows are a stride
  apart. Copying it once into a contiguous buffer, in the order it will be read, pays off when
  the copy is read many times. Zero padding at the edges lets one kernel serve every tile.

A tiled layout: a 3 × 5 grid with tile 2. `.` is padding (stored as 0):
```text
 grid                 tiled buffer, one group per tile
  0  1  2  3  4       0 1 5 6 | 2 3 7 8 | 4 . 9 . | 10 11 . . | 12 13 . . | 14 . . .
  5  6  7  8  9
 10 11 12 13 14
```

## Vector widths
| type | AVX2 (lanes) | AVX-512 (lanes) | intrinsic suffix |
|---|---|---|---|
| `float` | `__m256` (8) | `__m512` (16) | `_ps` |
| `double` | `__m256d` (4) | `__m512d` (8) | `_pd` |

## Syntax you need
```cpp
__m256d halves = _mm256_set1_pd(0.5);                     // broadcast: every lane is 0.5
```
Forcing the scalar path on a CPU that has SIMD, at build time or at run time:
```cmake
target_compile_definitions(photo PRIVATE PHOTO_NO_SIMD)   # then #ifdef PHOTO_NO_SIMD in C++
```
```cpp
const bool forced = std::getenv("PHOTO_NO_SIMD") != nullptr;   // 02-tools L03
```

## Exercises
1. `tiled_size`, `to_tiles`, `from_tiles`: the layout above and its inverse.
2. `correlate`: add `taps[0]*x[j] + taps[1]*x[j+1] + ...` to every `out[j]`. Produce **four
   outputs per group** with four local totals, reading each tap once per group (the test counts
   reads). Leftover outputs go one at a time.
3. `correlate_chunked`: hand a kernel `chunk` taps at a time (the last piece may be shorter),
   with the matching part of `x`. The pieces add up to the whole, which is why the kernel uses `+=` (uses 01-core L11).
4. `correlate_avx2`, for `float` and `double`: two vector accumulators per step (16 floats or
   8 doubles), each tap broadcast once per step, leftovers in scalar code (uses L04).

## Run
From `03-machine/lessons`:
```sh
cmake --preset debug && cmake --build --preset debug --target lesson06 && ctest --preset debug -L L06
```

## Check yourself
1. In exercise 2, how many times is a tap read per output with groups of four? Of eight?
2. What limits how many accumulators you can keep? (How many vector registers are there?)
3. When does packing cost more than it saves?
