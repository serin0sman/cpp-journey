# 06. Measurement and statistics

**Book:** read *A Tour of C++* (3rd ed.) §16.2, §17.3, §17.5 first. The lesson adds what you need beyond it.
Book: A Tour of C++ (3rd ed) §13.5, §16.2, §17.2, §17.5 · Builds on: core L10, L11 and L01 · Prepares: benchlab's timing, summaries, resampling and decision rule

## Coming from other languages
- Time needs types: `<chrono>` durations know their unit; converting to a coarser one must be spelled out.
- Time intervals with `steady_clock`; `system_clock` can jump.
- No built-in median or percentile. `std::nth_element` partially sorts; NaN breaks the ordering that sorting needs.
- Integer division truncates, `0.07 * 100` is not exactly 7, and `std::accumulate(..., 0)` sums in `int`.
- Random numbers = an *engine* you seed plus a *distribution*. Engine output is the same everywhere;
  distributions and `std::shuffle` may differ between standard libraries.

## What benchlab computes
Timings are noisy and lopsided (interruptions only make a run slower), so one number or a mean misleads.
- **Median**: the middle of the sorted samples. One stalled run barely moves it.
- **MAD**: the median of |x - median|, the typical distance from the middle.
- **IQR**: the 75 % point minus the 25 % point, the width of the middle half. A point between two
  samples is interpolated, as in exercise 3 (exact rule: SPEC §7.1).
- **Bootstrap confidence interval**: you cannot repeat the whole experiment 1000 times, so draw n
  values from your n samples *with replacement*, take their median, and repeat. The middle 95 % of
  those medians shows where the median could easily have landed.
- **p-value**: *if there were no difference*, how often would chance alone give a gap at least this
  big? Small means surprising. It is not the chance of "no difference", and says nothing about size.
- **Permutation test** (exercise 6): with no difference, group labels are arbitrary. Reshuffle and count.
- **Mann-Whitney U**: the same idea on ranks. U counts the pairs (one value from each group) in which
  the second group's is larger, a tie counting half. With no difference U is about n1*n2/2, standard
  deviation sqrt(n1*n2*(n1+n2+1)/12). Small groups: count the labellings exactly. Larger ones: normal
  curve (`std::erfc`), with a correction for ties.
- **Effect size**: how big, as opposed to how sure. Cliff's delta is (pairs where the candidate is
  larger - pairs where it is smaller) / all pairs, from -1 to 1.

## Syntax you need
```cpp
using Clock = std::chrono::steady_clock;
Clock::time_point t0 = Clock::now();
auto d = Clock::now() - t0;                            // a duration in the clock's own unit
auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(d);    // still a duration
ns.count();                                            // the bare number

std::nth_element(v.begin(), v.begin() + 2, v.end());   // <algorithm>: v[2] is as if sorted
std::sort(v.begin(), v.end());
auto it = std::upper_bound(v.begin(), v.end(), x);     // first element greater than x (sorted v)
std::mt19937_64 engine(seed);                          // <random>
std::uniform_int_distribution<int> die(1, 6);          // both ends included
int roll = die(engine);
std::shuffle(cards.begin(), cards.end(), engine);
std::ceil(x);  std::pow(x, n);  std::erfc(z);  std::lgamma(x);      // <cmath>
```

## Exercises
1. `Stopwatch<Clock>`: a clock as a template parameter, so tests can fake time.
2. `nearest_rank`: order statistics. (benchlab's quantile is defined differently: SPEC §7.1.)
3. `interpolate`: index and fraction arithmetic.
4. `collision_rate`: simulation by drawing with replacement.
5. `coin_p_value`: what a p-value means; large binomial coefficients overflow integers.
6. `permutation_p_value`: a p-value for two groups, by seeded `std::shuffle`.

## Run
From `02-tools/lessons`:
```sh
cmake --preset debug && cmake --build --preset debug --target lesson06 && ctest --preset debug -L L06
```

## Check yourself
1. Why report a median and a spread instead of one timing, or a mean?
2. A difference has a tiny p-value and is 0.1 % large. Is it a regression?
3. What has to be recorded for someone else to reproduce a resampled interval?
