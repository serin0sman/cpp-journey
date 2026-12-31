#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>

namespace ex {

enum class Isa { scalar, avx2, avx512 };

// ---- 1, 2 --------------------------------------------------------------------
// Bit i set for i < remaining; only 16 bits exist.
std::uint16_t tail_mask(std::size_t remaining);

// Can this CPU run code built for isa? scalar: always.
bool cpu_supports(Isa isa);
// The widest supported one.
Isa best_isa();

// ---- 3: out[i] = scale * x[i] + shift ----------------------------------------
// The three kernels assume x.size() == out.size() and that the CPU can run them.
void affine_scalar(std::span<const float> x, float scale, float shift, std::span<float> out);
__attribute__((target("avx2,fma")))
void affine_avx2(std::span<const float> x, float scale, float shift, std::span<float> out);
__attribute__((target("avx512f")))
void affine_avx512(std::span<const float> x, float scale, float shift, std::span<float> out);
// Checks, then calls the kernel for isa.
void affine(Isa isa, std::span<const float> x, float scale, float shift, std::span<float> out);

// ---- 4: number of elements greater than limit --------------------------------
std::size_t count_above_scalar(std::span<const float> x, float limit);
__attribute__((target("avx2")))
std::size_t count_above_avx2(std::span<const float> x, float limit);
// isa may be scalar or avx2 or avx512 (the avx2 kernel is fine for avx512).
std::size_t count_above(Isa isa, std::span<const float> x, float limit);

}  // namespace ex
