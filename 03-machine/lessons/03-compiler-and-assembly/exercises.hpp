#pragma once

#include <array>
#include <cstddef>
#include <span>
#include <stdexcept>
#include <string_view>

namespace ex {

// ---- 1, 2 (define in exercises.cpp) ------------------------------------------
bool overlaps(std::span<const float> a, std::span<const float> b);

// out[i] = a[i] + b[i] for n elements. Precondition: out overlaps neither input
// (a and b are only read, so they may overlap each other).
void add_disjoint(float* out, const float* a, const float* b, std::size_t n);

// Safe for any overlap. std::invalid_argument if the three sizes differ.
void add(std::span<float> out, std::span<const float> a, std::span<const float> b);

// ---- 3 -----------------------------------------------------------------------
// result[j] = values[j] + values[j + Lanes] + values[j + 2 * Lanes] + ...
template <std::size_t Lanes>
std::array<float, Lanes> lane_sums([[maybe_unused]] std::span<const float> values) {
  static_assert(Lanes > 0);
  // YOUR TASK:
  throw std::logic_error("TODO: lane_sums");
}

// ---- 4, 5 (define in exercises.cpp) ------------------------------------------
enum class Kind { other, broadcast, scalar, packed128, packed256, packed512 };

Kind classify(std::string_view line);

struct Mix {
  std::size_t scalar{};
  std::size_t packed{};
  std::size_t fused{};        // fused multiply-add family, scalar or packed
  std::size_t broadcasts{};
  std::size_t widest_bits{};  // 0, 128, 256 or 512: widest packed arithmetic seen
};

Mix instruction_mix(std::string_view listing);

}  // namespace ex
