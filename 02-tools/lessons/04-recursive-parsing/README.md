# 04. Recursive parsing
Book: A Tour of C++ (3rd ed) §2.5, §15.4.1, §16.3 · Builds on: core L07, L11, L13 and L02 · Prepares: benchlab's JSON config and baseline parser

## Coming from other languages
- No dynamic typing. `std::variant` is a closed set of types and you must say which you hold
  (`std::any` takes any copyable type, but you still name the type to get the value back).
- A type can contain itself only through indirection, such as a `std::vector` of itself.
- `text[text.size()]` on a `string_view` is out of bounds: check before every look ahead.
- `<cctype>` functions need an `unsigned char`; passing a negative `char` (a byte above 127 here) is
  undefined behaviour.
- Recursion uses the real stack. Deep input crashes the program unless you set a limit.

## Syntax you need
```cpp
std::variant<int, std::string> v = 3;          // <variant>
std::holds_alternative<int>(v);                // true
std::get<int>(v);                              // throws std::bad_variant_access if wrong
if (int* n = std::get_if<int>(&v)) { use(*n); }
std::visit([](const auto& x) {
    using T = std::decay_t<decltype(x)>;
    if constexpr (std::is_same_v<T, int>) { /* int */ } else { /* string */ }
}, v);

struct Folder { std::vector<Folder> inside; };
std::function<int(int)> f = [](int n) { return n + 1; };   // <functional>: any callable
```

## Exercises
1. `describe`: `std::visit`.
2. `to_text`: visit plus recursion.
3. `read`: recursive descent, one function per grammar rule, one position in a `string_view`.
4. Text and comments.
5. `ReadError` with line and column (core L07), integer range (core L13), a depth limit.
6. `evaluate`: a table of named callables with `std::function`.

Afterwards, point a fuzz target of your own (L02) at `read`: only `ReadError` may come out.

`read` records a position only for its own errors. A program that rejects a value *later* (benchlab's
config checks) has to keep the line and column in every node while parsing.

## Run
From `02-tools/lessons`:
```sh
cmake --preset debug && cmake --build --preset debug --target lesson04 && ctest --preset debug -L L04
```

## Check yourself
1. What must every `visit` handler do for the call to compile?
2. Which is cheaper to track while parsing: an offset, or line and column? When do you need each?
3. Why is a depth limit a security feature?
