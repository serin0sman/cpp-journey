#pragma once

#include <cstddef>
#include <span>
#include <stdexcept>

namespace ex {

// ---- 1. Tiled layout ---------------------------------------------------------
// A rows x cols row-major grid rearranged so that every tile x tile square is
// contiguous. Tiles go left to right, then top to bottom; row-major inside a
// tile. Tiles cut off by the right or bottom edge are zero-padded to full size.

// Elements in the tiled form, padding included. std::invalid_argument if tile == 0.
std::size_t tiled_size(std::size_t rows, std::size_t cols, std::size_t tile);

// std::invalid_argument if tile == 0, src.size() != rows * cols,
// or dst.size() != tiled_size(rows, cols, tile).
void to_tiles(std::span<const float> src, std::size_t rows, std::size_t cols, std::size_t tile,
              std::span<float> dst);

// The inverse: src is tiled, dst is rows * cols. Padding is ignored. Same checks.
void from_tiles(std::span<const float> src, std::size_t rows, std::size_t cols, std::size_t tile,
                std::span<float> dst);

// ---- 2. Register blocking ----------------------------------------------------
// For every j < out.size():  out[j] += sum over t of taps[t] * x[j + t].
// Taps provides size() and operator[](t).
// std::invalid_argument unless taps is non-empty and
// x.size() == out.size() + taps.size() - 1.
template <class Taps>
void correlate([[maybe_unused]] std::span<const float> x, [[maybe_unused]] const Taps& taps,
               [[maybe_unused]] std::span<float> out) {
  // YOUR TASK:
  throw std::logic_error("TODO: correlate");
}

// ---- 3. A long sum in pieces -------------------------------------------------
// Calls kernel(x_part, taps_part, out) for consecutive pieces of at most `chunk`
// taps, in order. kernel has the contract of correlate, so together the calls
// add the full result to out. std::invalid_argument if chunk == 0.
template <class Kernel>
void correlate_chunked([[maybe_unused]] std::span<const float> x,
                       [[maybe_unused]] std::span<const float> taps,
                       [[maybe_unused]] std::span<float> out, [[maybe_unused]] std::size_t chunk,
                       [[maybe_unused]] Kernel kernel) {
  // YOUR TASK:
  throw std::logic_error("TODO: correlate_chunked");
}

// ---- 4. Broadcast and accumulate (define in exercises.cpp) -------------------
// Same result as correlate. Sizes are already valid and the CPU has AVX2 + FMA.
__attribute__((target("avx2,fma")))
void correlate_avx2(std::span<const float> x, std::span<const float> taps, std::span<float> out);
__attribute__((target("avx2,fma")))
void correlate_avx2(std::span<const double> x, std::span<const double> taps, std::span<double> out);

}  // namespace ex
