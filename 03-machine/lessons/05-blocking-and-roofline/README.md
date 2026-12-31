# 05. Blocking and the roofline

Book: A Tour of C++ (3rd ed) §7.3 (roofline: Williams, Waterman, Patterson, CACM 2009) · Builds on: 01-core L02, L10, L11; L01, L02 · Prepares: cache blocking, roofline analysis

## Coming from other languages
- Big-O ignores the memory hierarchy. Two O(n²) walks over the same data can differ hugely.
- **Tiling** reorders work so a small piece of the data is reused while it is still in cache.
- Unsigned arithmetic wraps silently: `begin + step` can pass the largest `std::size_t`.
- Integer division truncates, and `-Wconversion` wants risky conversions spelled out.

## The roofline model
- **Arithmetic intensity** `I` = floating-point operations / bytes moved to and from memory.
- **Attainable GFLOP/s** = `min(peak, I × bandwidth)`.
- **Ridge point** = `peak / bandwidth`. Below it you are memory-bound, at or above it compute-bound.

## Finding your machine's two numbers
- **Peak, one core** = clock (GHz) × lanes per vector × 2 (an FMA is a multiply and an add)
  × vector FMAs finished per cycle. Example: 3 GHz, two 256-bit FMAs per cycle, `float`:
  3 × 8 × 2 × 2 = 96 GFLOP/s; `double` has half the lanes, so 48. FMAs per cycle differ by
  CPU and width: look yours up in the vendor's optimisation guide.
- **Bandwidth**: time a triad (exercise 3's loop, timed as in L02) over arrays several times
  your last-level cache (`lscpu`) and divide bytes by seconds. A store usually reads the cache line first, so real traffic can
  exceed the simple count.
- A textbook intensity counts each operand moved once. Real code may re-read or copy data:
  say which you assumed.

## Syntax you need
```cpp
template <class Visit> void each_digit(int number, Visit visit);   // any callable, no std::function
each_digit(42, [&total](int d) { total += d; });

const auto wide = std::uint64_t{a} * b;       // a, b are uint32_t: widen BEFORE multiplying
const double root = std::sqrt(static_cast<double>(count));        // <cmath>
```

## Exercises
1. `for_each_chunk`: call `fn(begin, end)` for consecutive half-open pieces of `[0, n)`, each
   `chunk` long except possibly the last. `chunk == 0` throws `std::invalid_argument`. Any `n`
   must work.
2. `transpose_tiled`: `out(c, r) = in(r, c)`, finishing one `tile × tile` square before touching
   the next (use 1). The test watches the order of reads. Bad `tile` or shapes throw
   `std::invalid_argument`.
3. `triad_cost` (`a[i] = b[i] + s * c[i]`, `double`) and `gemv_cost` (`y += A x`, `float`):
   FLOPs and bytes. Count every input element as read once from memory, and every output
   element as written once (read too, if the old value is needed).
4. `intensity`, `attainable_gflops`, `ridge_intensity`, `bound_for`: the model above.
   Zero bytes throws `std::invalid_argument`.
5. `largest_tile`: the largest edge `b` such that `tiles` square `b × b` tiles fit in
   `cache_bytes`. A zero element size or tile count throws `std::invalid_argument`.

## Run
From `03-machine/lessons`:
```sh
cmake --preset debug && cmake --build --preset debug --target lesson05 && ctest --preset debug -L L05
```

## Check yourself
1. Why is the largest tile that fits in the cache not always the fastest one?
2. A kernel has intensity below the ridge point. Would wider SIMD help?
3. Which caches are private to a core on your CPU, and how big is each (`lscpu -C`, `ONE-SIZE`)?
