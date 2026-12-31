# 12. Compile time
Book: A Tour of C++ (3rd ed) §1.6, §4.5.2, §7.4, §8.2, §16.4; cppreference "std::ratio" · Builds on: L02, L06, L10 · Prepares: capstone stages 1, 2, 4 and 5

## Coming from other languages
- Some of your code runs **inside the compiler**. A mistake there is a build error.
- `constexpr` on a function means "may run at compile time". A `constexpr` variable must be
  computed there. `static_assert(condition, "message")` stops the build if the condition is false.
- Inside a template, `if constexpr` discards the branch not taken, so that branch may use
  things the type does not have.
- Types can carry meaning: a tag used only as a template argument stores nothing, yet
  `Price<Euro>` and `Price<Yen>` are different types. (A tag kept as a plain *member* would take
  space: even an empty object has a size.)
- A `requires` clause removes a function from consideration ("no matching function", or "no match for" an operator). A
  `static_assert` in the body keeps it and prints your own message.

## Syntax you need
```cpp
constexpr int cube(int n) { return n * n * n; }
static_assert(cube(2) == 8, "cube is broken");

using Score = long long;                               // alias
template <class T> using Row = std::vector<T>;         // alias template

std::is_pointer_v<T>    std::is_same_v<A, B>           // <type_traits>
std::is_integral_v<T>   std::is_floating_point_v<T>    // whole numbers, real numbers
std::is_arithmetic_v<T>                                // either of those two
std::is_convertible_v<const T&, Id>                    // ask about the type you really hold
typename T::value_type                                 // a container's element type
std::conditional_t<(sizeof(T) > 4), T, long>           // picks one of two types
if constexpr (std::is_pointer_v<T>) { } else { }

template <class T>
concept Labelled = requires(const T& t) { { t.label() } -> std::convertible_to<std::string>; };
template <Labelled T> void show(const T& item);        // <concepts>

std::ratio<6, 8>::num;                                 // 3: <ratio> reduces fractions
std::ratio_add<std::ratio<1, 2>, std::ratio<1, 3>>     // ratio<5, 6>; other operations exist too
std::ratio_greater_v<A, B>
```

## Exercises (in `exercises.hpp`, easiest first)
**Write your code in `exercises.hpp`.** Each thing to write has a `YOUR TASK` comment above it
saying what to do. Go top to bottom. The whole lesson must compile before any test runs.
To run one exercise's tests after building: `./build/debug/lesson12 "[ex1]"`.

1. `count_char`: a `constexpr` function with a loop.
2. `widened_t`: an alias built from type traits.
3. `byte_count`: `if constexpr` on the kind of type.
4. Gear trains: compute with `std::ratio` in types.
5. `Point` and `Offset`: tags that stop two coordinate spaces from mixing.
6. `HasArea` and `total_area`: write a concept and use it as a constraint.

After 6, call `total_area` on a `std::vector<int>` and read the error. Then remove the line.

## Run
From `01-core/lessons`:
```sh
cmake --preset debug && cmake --build --preset debug --target lesson12 && ctest --preset debug -L L12
```

## Check yourself
1. What is the difference between `if` and `if constexpr` inside a template?
2. When would you rather have a `static_assert` message than a constraint?
3. Why does a `Point<Screen>` need no more memory than two `int`s?
