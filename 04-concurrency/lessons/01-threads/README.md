# 01. Threads

**Book:** read *A Tour of C++* (3rd ed.) §18.1–18.2 first. The lesson adds what you need beyond it.
Book: A Tour of C++ (3rd ed) §18.2, §15.2.1 · Builds on: 01-core L08 (RAII), L09 (move), L11 (lambdas), 02-tools L02 (sanitizers) · Prepares: stages 5 and 7 (worker threads, joining)

## Coming from other languages
- No GIL. Threads really run at once. Two threads touching one object, at least one writing,
  with nothing ordering them, is a **data race: undefined behaviour**, not "a slightly wrong count".
- `++n` is read, add, write. It is not one step.
- Destroying a `std::thread` that was never joined or detached calls `std::terminate`.
  `std::jthread` joins itself in its destructor.
- An exception that leaves a thread's function calls `std::terminate`. A `try` around
  `join()` catches nothing.
- Thread arguments are **copied** (or moved) into the thread. A `T&` parameter needs
  `std::ref(x)`. But copying a lambda does not copy what it captured by reference: every
  copy still refers to the same variable, so threads can race through it.
- A lambda that captures `[&]` must not outlive the locals it refers to. A loop variable
  captured by reference changes under the thread's feet.
- Different elements of a `vector` may be written by different threads, except in
  `vector<bool>`, which packs several elements into one byte.

## Syntax you need
```cpp
std::thread t(greet, "bob");            // starts now; arguments are copied
t.join();                               // wait; do this (or detach) before ~thread
std::jthread j([n] { bake(n); });       // joins when j is destroyed
std::jthread k(fill, std::ref(basket)); // pass by reference on purpose

std::vector<std::jthread> crew;
crew.emplace_back([] { sweep(); });     // threads are movable, not copyable

std::exception_ptr e = std::current_exception();  // inside a catch block
if (e) std::rethrow_exception(e);                 // later, possibly elsewhere
```
**TSan** (ThreadSanitizer) finds races that happen to "work". A report shows two stacks
(`Write of size 8` / `Previous write`) and where each thread was created. Fix the sharing,
never the timing.

## Exercises
Edit `exercises.hpp` (templates) and `exercises.cpp`.
1. `run_workers`: start `count` threads, then wait for all; each gets its own index. (`std::jthread`)
2. `slice_sums`: sum contiguous slices of a vector, one thread per slice, no shared writes.
   (per-thread result slots; `std::invalid_argument`)
3. `ThreadGroup`: own several `std::thread`s and never destroy one unjoined. (RAII, uses 01-core L08)
4. `error_from_thread`: get an exception from a worker thread back to the caller.
   (`std::exception_ptr`)

## Run
From `04-concurrency/lessons`:

    cmake --preset debug && cmake --build --preset debug --target lesson01 && ctest --preset debug -L L01
    cmake --preset tsan  && cmake --build --preset tsan  --target lesson01 && ctest --preset tsan  -L L01

## Check yourself
1. Why can `try { std::jthread t(boom); } catch (...) {}` not catch what `boom` throws?
2. When is it safe for two threads to read the same `std::map` with no lock?
3. What does `std::jthread` do in its destructor that `std::thread` does not?
