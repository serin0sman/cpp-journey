#include "exercises.hpp"

#include <immintrin.h>

namespace ex {

std::size_t tiled_size([[maybe_unused]] std::size_t rows, [[maybe_unused]] std::size_t cols,
                       [[maybe_unused]] std::size_t tile) {
  // YOUR TASK:
  throw std::logic_error("TODO: tiled_size");
}

void to_tiles([[maybe_unused]] std::span<const float> src, [[maybe_unused]] std::size_t rows,
              [[maybe_unused]] std::size_t cols, [[maybe_unused]] std::size_t tile,
              [[maybe_unused]] std::span<float> dst) {
  // YOUR TASK:
  throw std::logic_error("TODO: to_tiles");
}

void from_tiles([[maybe_unused]] std::span<const float> src, [[maybe_unused]] std::size_t rows,
                [[maybe_unused]] std::size_t cols, [[maybe_unused]] std::size_t tile,
                [[maybe_unused]] std::span<float> dst) {
  // YOUR TASK:
  throw std::logic_error("TODO: from_tiles");
}

void correlate_avx2([[maybe_unused]] std::span<const float> x,
                    [[maybe_unused]] std::span<const float> taps,
                    [[maybe_unused]] std::span<float> out) {
  // YOUR TASK:
  throw std::logic_error("TODO: correlate_avx2 (float)");
}

void correlate_avx2([[maybe_unused]] std::span<const double> x,
                    [[maybe_unused]] std::span<const double> taps,
                    [[maybe_unused]] std::span<double> out) {
  // YOUR TASK:
  throw std::logic_error("TODO: correlate_avx2 (double)");
}

}  // namespace ex
