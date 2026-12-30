#pragma once

// Reference GEMM and deterministic input generation for the Level 3 oracle.
//
// The reference is deliberately a simple (i, j, k) triple loop: easy to audit
// and clearly not optimised. It is the correctness oracle, not a performance
// baseline and not a skeleton for your kernels.

#include <cstddef>
#include <cstdint>

namespace minigemm::oracle {

// Fixed seeds shared by the oracle checker and the benchmark's correctness
// gate, so both feed the candidate the same deterministic inputs.
inline constexpr std::uint64_t kSeedA = 0x9e3779b97f4a7c15ULL;
inline constexpr std::uint64_t kSeedB = 0xd1b54a32d192ed03ULL;

inline std::uint64_t splitmix64(std::uint64_t& state) {
  state += 0x9e3779b97f4a7c15ULL;
  std::uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}

// Fill `count` values with a reproducible sequence in [-1, 1).
template <typename T>
void fill_deterministic(T* data, std::size_t count, std::uint64_t seed) {
  std::uint64_t state = seed;
  for (std::size_t index = 0; index < count; ++index) {
    const std::uint64_t bits = splitmix64(state);
    const double unit = static_cast<double>(bits >> 11U) * (1.0 / 9007199254740992.0);
    data[index] = static_cast<T>(unit * 2.0 - 1.0);
  }
}

// Reference C = A * B for row-major, tightly packed operands, beta = 0.
template <typename T>
void gemm(int m, int n, int k, const T* a, const T* b, T* c) {
  const std::size_t rows = static_cast<std::size_t>(m);
  const std::size_t cols = static_cast<std::size_t>(n);
  const std::size_t inner = static_cast<std::size_t>(k);
  for (std::size_t i = 0; i < rows; ++i) {
    for (std::size_t j = 0; j < cols; ++j) {
      T sum = T{0};
      for (std::size_t p = 0; p < inner; ++p) {
        sum += a[i * inner + p] * b[p * cols + j];
      }
      c[i * cols + j] = sum;
    }
  }
}

}  // namespace minigemm::oracle
