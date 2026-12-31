# 08. Ownership and RAII
Book: A Tour of C++ (3rd ed) §5.2.2, §5.5.3, §6.3, §15.2.1 · Builds on: L04, L05, L07 · Prepares: the value types of capstone stages 1 to 4, and every later module

## Coming from other languages
- There is no garbage collector and no `with` or `finally`. An object dies at a known
  point: at the end of its scope, or when its owner dies. Its **destructor** runs then.
- That also happens while an exception travels to its `catch` (stack unwinding). If nothing
  catches it, destructors may not run at all.
- Locals die in reverse order of construction, members in reverse order of declaration.
- **RAII:** acquire in the constructor, release in the destructor. Then nobody can forget.
- **Rule of zero:** if every member already cleans up after itself (`vector`, `string`,
  `unique_ptr`), write no destructor at all.
- A raw `T*` or `T&` should mean "look, do not own". No `new` or `delete` in this lesson.

## Syntax you need
```cpp
class Lamp {
public:
    explicit Lamp(int watts);
    ~Lamp();                                 // runs when a Lamp dies
    Lamp(const Lamp&) = delete;              // forbid copying
    Lamp& operator=(const Lamp&) = delete;
};

std::unique_ptr<Lamp> a = std::make_unique<Lamp>(40);   // <memory>: one owner
std::unique_ptr<Lamp> b = std::move(a);                 // hand over; a is now null
Lamp* seen = b.get();                                   // look without owning
if (!a) { }
std::shared_ptr<int> p = std::make_shared<int>(7);      // several owners, counted
std::shared_ptr<int> q = p;                             // p.use_count() == 2
```
A `unique_ptr` cannot be copied, only moved. L09 explains what `std::move` really does.
Move assignment `x = std::move(y);` takes the pointer out of `y` *before* it destroys what
`x` held, so it is safe even if `y` lives inside the object that `x` owned.
`x.reset(y.get())` is not a transfer: two owners would then free the same object.

## Exercises (in `exercises.hpp`, easiest first)
**Write your code in `exercises.hpp`.** Each thing to write has a `YOUR TASK` comment above it
saying what to do. Go top to bottom. The whole lesson must compile before any test runs.
To run one exercise's tests after building: `./build/debug/lesson08 "[ex1]"`.

1. `Tracer`: write a constructor and a destructor, and watch the order they run in.
2. `Ticket`: an RAII owner for a take-it, give-it-back resource (a stand-in for files and
   locks). Copying a `Ticket` must not compile.
3. `LinkedStack`: a stack of nodes owned through `std::unique_ptr`, with no destructor.
   `std::optional` from L04 for the empty case.
4. `make_team`: `std::shared_ptr`, so that several players share one score.

## Run
From `01-core/lessons`:
```sh
cmake --preset debug && cmake --build --preset debug --target lesson08 && ctest --preset debug -L L08
```
Then once with `asan` in place of `debug`: it reports leaks and use-after-free.

## Check yourself
1. A function returns early from the middle of its body. Which destructors run, and when?
2. Why can a `unique_ptr` not be copied? What would go wrong if it could?
3. When would you pick `shared_ptr` over `unique_ptr`, and what does that cost?
