# 05. Cancellation and determinism

**Book:** read *A Tour of C++* (3rd ed.) §18.5.4 first. The lesson adds what you need beyond it.
Book: A Tour of C++ (3rd ed) §18.5.4, §17.5; pthread_setaffinity_np(3); openmp.org · Builds on: L01, L02, 02-tools L06 (`<random>` seeds) · Prepares: stage 11 (`parfarm`)

## Coming from other languages
- C++ cannot kill a thread. Cancellation is **cooperative**: `request_stop()` sets a flag
  and the thread has to look at it.
- A `std::jthread` passes a `std::stop_token` to a function that takes one first. Its
  destructor requests stop, then joins.
- An ordinary wait never notices a stop. `std::condition_variable_any` has a `wait`
  overload that takes the token.
- A shared generator is a race, and even when locked its output depends on who got there
  first. Reproducible work needs a generator **per job** (not per thread), seeded from
  (master seed, job id). Adding seeds collides: 1+2 == 2+1.
- Affinity is an operating system feature, not standard C++.
- `num_threads(n)` is a request: limits (`OMP_THREAD_LIMIT`, dynamic adjustment) can give
  a smaller team. The test switches dynamic adjustment off before counting threads.
- OpenMP is a compiler extension. Without `-fopenmp` the pragma is silently ignored.
  GCC's OpenMP runtime is invisible to TSan (false races), so this lesson's tsan build
  turns OpenMP off (see `lesson.cmake`). The same happens, with a CMake warning, if your
  compiler has no OpenMP (clang without `libomp`).

## Syntax you need
```cpp
std::jthread t([](std::stop_token stop) { while (!stop.stop_requested()) poll_once(); });
t.request_stop();
std::stop_source source;   source.get_token();   source.request_stop();

std::condition_variable_any cv;
bool fed = cv.wait(lock, stop, [&] { return food > 0; });  // false: stopped, still hungry

std::seed_seq mix{low_word, high_word};
std::mt19937 engine{mix};
std::uniform_int_distribution<int> coin{0, 1};            // coin(engine)

cpu_set_t set; CPU_ZERO(&set); CPU_SET(3, &set); CPU_ISSET(3, &set);   // <sched.h>
pthread_setaffinity_np(pthread_self(), sizeof set, &set);             // <pthread.h>, 0 = ok
sched_getaffinity(0, sizeof set, &set);      sched_getcpu();

#pragma omp parallel for reduction(* : product) num_threads(3)
for (int i = 1; i <= 9; ++i) product *= i;
```

## Exercises
Edit `exercises.hpp` and `exercises.cpp`.
1. `roll_dice`: the same (seed, player) always gives the same rolls. (`std::seed_seq`)
2. `process_until_stopped`: give up between items when asked. (`std::stop_token`)
3. `Answer`: wait for a value, or for a stop. (`std::condition_variable_any`, uses L02)
4. `allowed_cpus` / `pin_this_thread`: run the calling thread on one CPU. (Linux affinity)
5. `omp_total`: score every item in parallel and add up. (OpenMP `reduction`)

## Run
From `04-concurrency/lessons`:

    cmake --preset debug && cmake --build --preset debug --target lesson05 && ctest --preset debug -L L05
    cmake --preset tsan  && cmake --build --preset tsan  --target lesson05 && ctest --preset tsan  -L L05

## Check yourself
1. What happens to a `jthread` that never looks at its token when it is destroyed?
2. Why seed per job rather than per worker thread?
3. Which of your results would change if a reduction used `float` instead of an integer?
