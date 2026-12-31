# 02. Locks and condition variables

**Book:** read *A Tour of C++* (3rd ed.) §18.3.1, §18.4 first. The lesson adds what you need beyond it.
Book: A Tour of C++ (3rd ed) §18.3.1, §18.4 · Builds on: L01, 01-core L05 (classes), L08 (RAII) · Prepares: stages 1-4 and 7 (the queue, shutdown)

## Coming from other languages
- A `std::mutex` has no link to the data it guards. You make the link: put both in one class,
  keep both private, lock in **every** member that touches the data, readers too.
- Do not call `lock()` / `unlock()` by hand. A lock object releases on every exit, throws included.
- A `const` member that must lock needs a `mutable std::mutex`.
- Two threads locking two mutexes in opposite orders can deadlock. Locking the same
  `std::mutex` twice in one thread is undefined behaviour.
- A condition variable can wake with nobody notifying (**spurious wakeup**), and a notify
  with nobody waiting is lost. So wait for a *fact* (a predicate on guarded state), never
  for "a signal".
- Anything that can block forever needs a way out: a flag such as `closed`, set under the
  lock, part of the predicate, followed by `notify_all()`.
- A reference or iterator into guarded data is unprotected once the lock is gone. Return copies.

## Syntax you need
```cpp
std::mutex m;
{ std::lock_guard lock{m}; ++hits; }              // unlocked at }
std::scoped_lock both{left_mutex, right_mutex};   // several at once, deadlock-free

std::condition_variable cv;                       // shares m with kettle_boiled

void drink() {                                    // the waiting thread
    std::unique_lock lock{m};                     // cv needs unique_lock
    cv.wait(lock, [] { return kettle_boiled; });  // unlocks while asleep, re-checks
    pour();                                       // wait returned: m is locked again
}
void boil() {                                     // another thread
    { std::lock_guard g{m}; kettle_boiled = true; }  // change the fact under the lock
    cv.notify_one();                              // or notify_all()
}
class Thermometer { mutable std::mutex mutex_; public: int read() const; };
```

## Exercises
Add the private members in `exercises.hpp`, write the bodies in `exercises.cpp`.
1. `Scoreboard`: a thread-safe wrapper around a map. (`std::lock_guard`, `mutable`)
2. `transfer` / `combined_balance`: two accounts, two mutexes. (`std::scoped_lock`; uses L01)
3. `Gate`: threads block until it is opened once. (`std::condition_variable` with a predicate)
4. `Budget`: a pool of units with blocking `acquire`, `release` and `close`.
   (the same tools; think about who must be woken)

## Run
From `04-concurrency/lessons`:

    cmake --preset debug && cmake --build --preset debug --target lesson02 && ctest --preset debug -L L02
    cmake --preset tsan  && cmake --build --preset tsan  --target lesson02 && ctest --preset tsan  -L L02

A test that times out usually means a deadlock. In gdb (02-tools L01): `thread apply all bt`.

## Check yourself
1. What does `cv.wait(lock, pred)` do with the mutex while the thread sleeps?
2. When can `notify_one()` wake the wrong thread and leave the right one asleep?
3. Why is "check `size()`, then call `pop()`" broken even if both lock internally?
