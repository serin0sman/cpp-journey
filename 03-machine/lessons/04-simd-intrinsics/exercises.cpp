// The SIMD functions below already carry their target attribute (see the header),
// so this whole file is compiled with no ISA flags.
#include "exercises.hpp"

#include <immintrin.h>

namespace ex {

std::uint16_t tail_mask([[maybe_unused]] std::size_t remaining) {
  // YOUR TASK:
  throw std::logic_error("TODO: tail_mask");
}

bool cpu_supports([[maybe_unused]] Isa isa) {
  // YOUR TASK:
  throw std::logic_error("TODO: cpu_supports");
}

Isa best_isa() {
  // YOUR TASK:
  throw std::logic_error("TODO: best_isa");
}

void affine_scalar([[maybe_unused]] std::span<const float> x, [[maybe_unused]] float scale,
                   [[maybe_unused]] float shift, [[maybe_unused]] std::span<float> out) {
  // YOUR TASK:
  throw std::logic_error("TODO: affine_scalar");
}

void affine_avx2([[maybe_unused]] std::span<const float> x, [[maybe_unused]] float scale,
                 [[maybe_unused]] float shift, [[maybe_unused]] std::span<float> out) {
  // YOUR TASK:
  throw std::logic_error("TODO: affine_avx2");
}

void affine_avx512([[maybe_unused]] std::span<const float> x, [[maybe_unused]] float scale,
                   [[maybe_unused]] float shift, [[maybe_unused]] std::span<float> out) {
  // YOUR TASK:
  throw std::logic_error("TODO: affine_avx512");
}

void affine([[maybe_unused]] Isa isa, [[maybe_unused]] std::span<const float> x,
            [[maybe_unused]] float scale, [[maybe_unused]] float shift,
            [[maybe_unused]] std::span<float> out) {
  // YOUR TASK:
  throw std::logic_error("TODO: affine");
}

std::size_t count_above_scalar([[maybe_unused]] std::span<const float> x,
                               [[maybe_unused]] float limit) {
  // YOUR TASK:
  throw std::logic_error("TODO: count_above_scalar");
}

std::size_t count_above_avx2([[maybe_unused]] std::span<const float> x,
                             [[maybe_unused]] float limit) {
  // YOUR TASK:
  throw std::logic_error("TODO: count_above_avx2");
}

std::size_t count_above([[maybe_unused]] Isa isa, [[maybe_unused]] std::span<const float> x,
                        [[maybe_unused]] float limit) {
  // YOUR TASK:
  throw std::logic_error("TODO: count_above");
}

}  // namespace ex
