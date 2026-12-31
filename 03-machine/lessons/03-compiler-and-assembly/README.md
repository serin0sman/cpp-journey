# 03. Compiler and assembly

Book: A Tour of C++ (3rd ed) §1.9 (the rest: GCC manual, `man g++`, `man objdump`) · Builds on: 01-core L01, L10, L13; L01-L02 · Prepares: auto-vectorised stages and assembly notes

## Coming from other languages
- The compiler rewrites your code. `-O0` is a literal translation; `-O2`/`-O3` inline, reorder
  and vectorise. `-march=native` lets it use this CPU's instructions (the binary may not run elsewhere).
- `inline` mainly means "may be defined in several files". Inlining (without link-time
  optimisation) needs the body to be visible, which is why small functions live in headers.
  Templates live there so that they can be instantiated.
- It must assume that a write through one pointer may change what another pointer to the same
  type reads (**aliasing**). `__restrict` promises that data written through this pointer is reached no
  other way. Inputs that are only read may share data. A broken promise is undefined behaviour.
- Floating-point addition is not associative, so the compiler may not regroup your sums
  unless you allow it (`-ffast-math`, which changes results). Different summation orders give
  slightly different answers, so results are compared with a tolerance (02-tools L01).

## Syntax you need
```cpp
void scale(int* __restrict out, const int* __restrict in, int n);  // promise: what out writes, in never reads
std::less<const int*> before;           // total order for pointers; raw < needs the same array
template <std::size_t N> std::array<int, N> firsts(std::span<const int> s);   // N fixed at compile time
template std::array<int, 4> firsts<4>(std::span<const int>);   // explicit instantiation
text.starts_with("mov");  text.ends_with("ss");  text.find("ymm") != std::string_view::npos
```

## Exercises
1. `overlaps`: do two spans share at least one element?
2. `add`: `out[i] = a[i] + b[i]`, with the result you would get if `a` and `b` were read
   completely before `out` was written, however they overlap. Use `add_disjoint` for the case
   where nothing overlaps, and put `__restrict` on its definition. Sizes must match
   (`std::invalid_argument`).
3. `lane_sums<N>`: lane `j` is the sum of the elements at indexes `j, j+N, j+2N, ...`
   (`N` independent accumulators, fixed at compile time).
4. `classify`: one line of `objdump -d --no-show-raw-insn -M intel`, with or without its
   `address:`.
   - Arithmetic is `add`, `sub`, `mul`, `div` (an optional `v` in front) and the fused
     `vfmadd…`, `vfmsub…`, `vfnmadd…`, `vfnmsub…`. Arithmetic ending `ss`/`sd` → `scalar`;
     ending `ps`/`pd` → packed, sized by the widest register named (`xmm`, `ymm`, `zmm`).
   - `vbroadcast…` (one value copied into every lane) → `broadcast`.
   - Anything else → `other`. That includes moves and `vxorps` (usually just zeroing a
     register): neither shows that arithmetic is vectorised.
5. `instruction_mix`: over a whole listing, count scalar, packed, fused and broadcast
   instructions, and the widest packed arithmetic.

## Run
From `03-machine/lessons`:
```sh
cmake --preset debug && cmake --build --preset debug --target lesson03 && ctest --preset debug -L L03
```

## Read what the compiler made
In a scratch file of your own, write a plain `float` sum loop. Compile it three ways and compare:
```sh
g++ -std=c++20 -O2 -march=native -fopt-info-vec -c sum.cpp -o sum_o2.o
g++ -std=c++20 -O3 -march=native -fopt-info-vec -c sum.cpp -o sum_o3.o
g++ -std=c++20 -O3 -march=native -ffast-math -fopt-info-vec -c sum.cpp -o sum_fast.o
objdump -d --no-show-raw-insn -M intel -C sum_o2.o     # then sum_o3.o and sum_fast.o
```
Do not trust the report alone: inside each loop, are the additions `…ss` or `…ps`? Then try
`exercises.cpp` and find `lane_sums<8>`. `-fopt-info-vec-missed` says why a loop was skipped.

## Check yourself
1. Why can the compiler vectorise independent lanes when it may not regroup one running sum?
2. What can go wrong if a `__restrict` promise is false?
3. A report says "vectorized". What would you still check in the assembly?
