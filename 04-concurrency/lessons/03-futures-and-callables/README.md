# 03. Futures and callables

**Book:** read *A Tour of C++* (3rd ed.) §16.3, §18.5 first. The lesson adds what you need beyond it.
Book: A Tour of C++ (3rd ed) §18.5, §16.3, §8.4, §16.6 · Builds on: L01, 01-core L07 (errors), L09 (move), L10 (templates), L11 (lambdas) · Prepares: stages 5 and 6 (`submit`)

## Coming from other languages
- Every lambda has its own unnamed type. `std::function<R(A...)>` can hold any **copyable**
  callable with that signature, at the cost of an indirect call and sometimes an allocation.
- A lambda that captured a `unique_ptr` is move-only, so `std::function` refuses it.
  `std::packaged_task` accepts it, and is itself move-only. (`std::move_only_function` is C++23.)
- In `template <class T> void f(T&& x)`, `T&&` is a **forwarding reference**: it binds to
  anything. `std::forward<T>(x)` passes it on as it came; `std::move` would steal from
  the caller's variable.
- A future is a one-shot channel: `get()` once. It returns the value or rethrows.
- A promise destroyed without being given anything makes `get()` throw `std::future_error`.
- With `std::async(std::launch::async, f)`, destroying the last future waits for `f`, so
  ignoring the result makes the call effectively synchronous. Without that policy the call
  may be **deferred**: it runs only when you `get()`, and never if you do not.

## Syntax you need
```cpp
std::function<double(double)> curve = [k](double x) { return k * x; };

template <class... Parts>                        // a parameter pack
void say(Parts&&... parts) {
    ((std::cout << std::forward<Parts>(parts)), ...);   // fold over the comma
}

std::promise<Cake> promise;
std::future<Cake> later = promise.get_future();  // take this before moving the promise
promise.set_value(cake);                         // or set_exception(exception_ptr)
auto error = std::make_exception_ptr(std::out_of_range{"no eggs"});

std::packaged_task<std::string()> task{[] { return std::string{"hi"}; }};
std::future<std::string> greeting = task.get_future();
task();                                          // runs it; move it to run it elsewhere

std::invoke(callable, a, b);                     // also works for member pointers
std::invoke_result_t<F, Args...>                 // the type that call would return

if constexpr (std::is_void_v<R>) { } else { }    // only the chosen branch is compiled
try { climb(); } catch (...) { rest(); throw; }  // `throw;` rethrows the same exception
decltype(auto) spot = lookup();                  // stays a reference if lookup returns one

auto later = [...crumbs = std::move(parts)]() mutable { eat(std::move(crumbs)...); };
std::vector<std::packaged_task<void()>> jobs;    // holds any move-only zero-argument callable
jobs.emplace_back(std::move(later));
```

## Exercises
Edit `exercises.hpp` and `exercises.cpp`.
1. `CommandTable`: named callables. (`std::function`, `std::optional`)
2. `fulfil_largest`: report a value **or** an exception through a `std::promise`.
3. `append_all`: any number of arguments, copied or moved as the caller passed them.
   (variadic template, `std::forward`)
4. `logged_call`: call anything with anything and hand back exactly its result. Get values
   working, then references, then `void`, then errors. (`std::invoke`, the lines above)
5. `start_each`: one thread per job, one future per job. (`std::packaged_task`, uses L01)
6. `Chores`: keep calls (callable **and** argument) to make later, once each. (lambda
   init-capture, `mutable`, `std::packaged_task<void()>`; `std::ref` when you mean "yours")

## Run
From `04-concurrency/lessons`:

    cmake --preset debug && cmake --build --preset debug --target lesson03 && ctest --preset debug -L L03
    cmake --preset tsan  && cmake --build --preset tsan  --target lesson03 && ctest --preset tsan  -L L03

## Check yourself
1. Why can a `packaged_task` not be stored in a `std::vector<std::function<void()>>`?
2. What is the difference between `std::move(x)` and `std::forward<T>(x)`?
3. Where does an exception thrown inside a `packaged_task` go, and when do you see it?
