# 10. Templates
Book: A Tour of C++ (3rd ed) §7.2, §7.3.1, §7.4 · Builds on: L04, L05, L06, L07 · Prepares: the `Quantity` class and its operator templates, capstone stages 1 to 4

## Coming from other languages
- A template is not one function that accepts anything. The compiler writes a **separate
  copy per type**; code that depends on `T` is only fully checked when that copy is made.
- So template definitions live in headers.
- Errors often point deep inside the template and are long. Read the first `error:` and the
  `required from here` lines, which lead back to your line.
- Deduction does not convert: `std::max(1, 2.5)` does not compile.
- A template parameter can be a value: `std::array<int, 4>` and `std::array<int, 5>` are
  different types.
- **Specialisation** gives particular types their own code, chosen at compile time.

## Syntax you need
```cpp
template <class T>
T twice(T x) { return x + x; }
twice(3);              // T = int, deduced
twice<double>(3);      // T chosen by hand

template <class T, int Width>
struct Shelf { std::array<T, Width> slots{}; };

template <class T> struct Icon       { static char get() { return '?'; } };
template <>        struct Icon<bool> { static char get() { return 'b'; } };   // one type
template <class U> struct Icon<U*>   { static char get() { return '*'; } };   // a family
```

## Exercises (in `exercises.hpp`, easiest first)
**Write your code in `exercises.hpp`.** Each thing to write has a `YOUR TASK` comment above it
saying what to do. Go top to bottom. The whole lesson must compile before any test runs.
To run one exercise's tests after building: `./build/debug/lesson10 "[ex1]"`.

1. `largest`: a function template, `std::optional` for the empty case (L07).
2. `repeat<N>`: a value as a template argument.
3. `FixedStack<T, N>`: a class template on top of `std::array`, no heap.
4. `Describe<T>`: full and partial specialisation. The capstone's `dimensions.hpp` names
   dimensions this way.
5. `Vec2<T>`: L06's `Vec2`, now for any element type. The given `v * s` only accepts an
   `s` of exactly type `T`. First see why that matters: add `auto probe = Vec2<double>{} * 2;`
   at the bottom of `exercises.hpp`, build, read the error and the notes under it, then
   delete the line. Then fix the signature and add `s * v`.

## Run
From `01-core/lessons`:
```sh
cmake --preset debug && cmake --build --preset debug --target lesson10 && ctest --preset debug -L L10
```

## Check yourself
1. Why can a template's definition not usually sit in a `.cpp` file?
2. When is a mistake inside a template body reported?
3. What is the difference between overloading a function and specialising a class template?
