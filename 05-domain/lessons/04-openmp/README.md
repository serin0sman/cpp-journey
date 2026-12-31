# 04. OpenMP

**Book:** read *A Tour of C++* (3rd ed.) §13.6 first. The lesson adds what you need beyond it.
Book: A Tour of C++ (3rd ed) §13.6, §18.2 (OpenMP itself is not in the book: see the GCC libgomp manual) · Builds on: L01, 04-concurrency L01, L05 · Prepares: stages 7–8

## Coming from other languages
- No global interpreter lock: threads really run together, and an unprotected shared write is a data race (UB).
- Variables declared outside the region are shared; those declared inside are private.
- A `#pragma omp` line is ignored if OpenMP is not enabled (here `lesson.cmake` enables it).
- Do not let an exception leave a parallel region: check arguments first.
- ThreadSanitizer cannot see inside GCC's OpenMP runtime and reports races that are not there, so the
  `tsan` preset builds this lesson *without* it. A passing `tsan` run says nothing about races here.

## Syntax you need
```cpp
#include <omp.h>   // omp_get_num_threads(), omp_get_thread_num(), omp_get_wtime()
#pragma omp parallel num_threads(n)
{
    #pragma omp single
    greet_once();
}
#pragma omp parallel for num_threads(n) schedule(static)        // or schedule(dynamic, 16)
for (int i = 0; i < doors; ++i) paint(i);
#pragma omp parallel for reduction(max : tallest)
```

## Determinism with floating point
- Addition is not associative (L01), so the result depends on the order of the additions.
- `reduction(+ : x)` splits the sum by thread and combines the parts in an unspecified order: the last
  bits can change with the thread count, or even between runs.
- To get identical results, make the order of additions independent of the threads: give each output
  its own slot and accumulate it serially, or sum fixed-size blocks in parallel and combine the block
  results serially in index order. Block size must not depend on the thread count.

## Pinning and scaling
`OMP_NUM_THREADS=8 OMP_PLACES=cores OMP_PROC_BIND=close ./program`
- *Pinning* keeps each thread on its core. `close` packs threads onto neighbouring cores; `spread`
  places them as far apart as possible. `taskset` limits which CPUs the program may use at all.
- A *CCD* is one of the separate dies inside some processors: a group of cores sharing an L3 cache.
  The 7950X3D has two, with different cache sizes and clocks, so placement changes timings. On any
  machine, `lscpu -e` shows which cores share an L3; report the layout of the one you measured.

Time a `release` build, take the median of several runs, report speedup `T1/Tp` and efficiency
`speedup/p`.

## Exercises (declarations in `exercises.hpp`, definitions in `exercises.cpp`)
1. `team_size`: a parallel region.
2. `square_into`: `parallel for` over a `std::span`.
3. `count_primes`: a reduction, and a schedule suited to uneven work.
4. `repeatable_sum`: bit-identical for every thread count (see above).
5. `scaling_table`: speedup and efficiency from measured times.

## Run
From `05-domain/lessons`:
```sh
cmake --preset debug && cmake --build --preset debug --target lesson04 && ctest --preset debug -L L04
```

## Check yourself
1. Why can `schedule(static)` waste cores when iteration costs differ?
2. Why is `reduction(+ : x)` safe from races but not necessarily repeatable?
3. What can make 16 threads slower than 8?
