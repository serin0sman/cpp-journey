# 04. SIMD intrinsics

Book: A Tour of C++ (3rd ed) §1.9 (not covered further: Intel Intrinsics Guide; GCC manual, "x86 Function Attributes" and "x86 Built-in Functions") · Builds on: 01-core L07; L01, L03 · Prepares: SIMD microkernel, scalar fallback, dispatch

## Coming from other languages
- NumPy picks vector instructions for you. Here **you** name the registers:
  `__m256` = 8 floats (AVX; we require AVX2 + FMA), `__m512` = 16 floats (AVX-512).
- Running an instruction the CPU lacks kills the program (`SIGILL`). Compile the fast paths
  for their instruction set, pick one **at run time**, and keep a scalar path.
- `load` requires aligned memory; `loadu` does not.
- A vector load or store past the end touches memory you do not own. Handle the **tail**:
  a scalar loop, or (AVX-512) a **mask** that switches lanes off.
- A fused multiply-add rounds once, so it can differ from a separately rounded `a * b + c`:
  usually in the last bit, by much more (relatively) when the two terms nearly cancel.

## Turning an instruction set on: how wide?
| Where | How | Reaches |
|---|---|---|
| one function | `__attribute__((target("avx2,fma")))` | that function only |
| one `.cpp` file | `set_source_files_properties(src/blur_avx2.cpp PROPERTIES COMPILE_OPTIONS "-mavx2;-mfma")` | everything compiled in that file |
| a whole target | `target_compile_options(photo PRIVATE -march=native)` | **every** file in it |

The last one is the trap: the flags also apply to your **scalar fallback**. The compiler may
auto-vectorise it (and even writes plain `float` maths with AVX instructions), so the "safe"
path dies with `SIGILL` on an older CPU, while working fine on yours. Keep baseline code in
files built without ISA flags. With per-file flags, also keep shared `inline` functions and
templates out of the flagged file: the linker keeps one copy, which may be the AVX one.
Check an object file with `objdump -d --no-show-raw-insn file.o | grep -cP '\tv|ymm|zmm'`
(`0` = no `v…` instructions: AVX scalar maths such as `vaddss` uses only `xmm` registers).

## Syntax you need
```cpp
#include <immintrin.h>

__attribute__((target("avx2"))) void twice8(std::int32_t* p) {          // 8 ints at once
  const __m256i v = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(p));
  _mm256_storeu_si256(reinterpret_cast<__m256i*>(p), _mm256_add_epi32(v, v));
}
bool ok = __builtin_cpu_supports("sse4.2") != 0;
int ones = std::popcount(0b1011u);                                        // <bit>
```
Float names to look up. AVX2: `_mm256_set1_ps` (one value into every lane), `_mm256_loadu_ps`,
`_mm256_storeu_ps`, `_mm256_fmadd_ps`, `_mm256_cmp_ps` (with `_CMP_GT_OQ`), `_mm256_movemask_ps`.
AVX-512: `_mm512_set1_ps`, `_mm512_loadu_ps`, `_mm512_storeu_ps`, `_mm512_fmadd_ps`, `__mmask16`,
`_mm512_maskz_loadu_ps`, `_mm512_mask_storeu_ps`. The `double` forms end in `_pd` (L06).
A kernel needs `"avx2,fma"` or `"avx512f"` as its target.

## Exercises
1. `tail_mask`: the 16-bit mask with the lowest `remaining` bits set (all 16 if more).
2. `cpu_supports`, `best_isa`: `avx2` means AVX2 **and** FMA; `avx512` means AVX-512F.
3. `affine_scalar`, `affine_avx2`, `affine_avx512`, `affine`: `out[i] = scale * x[i] + shift`.
   Any length, any alignment, nothing touched outside the spans. `affine` dispatches and throws
   `std::invalid_argument` for mismatched sizes or an unsupported ISA.
4. `count_above_scalar`, `count_above_avx2`, `count_above`: how many `x[i] > limit`
   (NaN never counts). Same dispatch rules.

## Run
From `03-machine/lessons`:
```sh
cmake --preset debug && cmake --build --preset debug --target lesson04 && ctest --preset debug -L L04
```
Tests for instructions your CPU lacks are skipped. Afterwards, look for `ymm`/`zmm` with
`objdump` (L03).

## Check yourself
1. Why must the dispatch check happen in code compiled for the baseline CPU?
2. Why might an unaligned pointer given to `_mm256_load_ps` crash in one build and not another?
3. Your tests pass here with `-march=native` on the whole target. What have you not tested?
