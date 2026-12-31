#pragma once

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace ex {

// Provided: a row-major matrix, so the exercises have something to work on.
class Matrix {
 public:
  Matrix(std::size_t rows, std::size_t cols) : rows_(rows), cols_(cols), data_(rows * cols) {}
  std::size_t rows() const noexcept { return rows_; }
  std::size_t cols() const noexcept { return cols_; }
  float& operator()(std::size_t r, std::size_t c) { return data_[r * cols_ + c]; }
  float operator()(std::size_t r, std::size_t c) const { return data_[r * cols_ + c]; }

 private:
  std::size_t rows_;
  std::size_t cols_;
  std::vector<float> data_;
};

// ---- 1 -----------------------------------------------------------------------
template <class Fn>
void for_each_chunk([[maybe_unused]] std::size_t n, [[maybe_unused]] std::size_t chunk,
                    [[maybe_unused]] Fn fn) {
  // YOUR TASK:
  throw std::logic_error("TODO: for_each_chunk");
}

// ---- 2 -----------------------------------------------------------------------
// Src and Dst provide rows(), cols() and operator()(r, c).
template <class Src, class Dst>
void transpose_tiled([[maybe_unused]] const Src& in, [[maybe_unused]] Dst& out,
                     [[maybe_unused]] std::size_t tile) {
  // YOUR TASK:
  throw std::logic_error("TODO: transpose_tiled");
}

// ---- 3, 4, 5 (define in exercises.cpp) ---------------------------------------
struct Cost {
  std::uint64_t flops{};
  std::uint64_t bytes{};
};

Cost triad_cost(std::size_t n);
Cost gemv_cost(std::size_t rows, std::size_t cols);

struct Machine {
  double peak_gflops{};
  double bandwidth_gbs{};  // gigabytes per second
};

enum class Bound { memory, compute };

double intensity(const Cost& cost);
double attainable_gflops(const Machine& machine, double flops_per_byte);
double ridge_intensity(const Machine& machine);
Bound bound_for(const Machine& machine, double flops_per_byte);

std::size_t largest_tile(std::size_t cache_bytes, std::size_t element_bytes, std::size_t tiles);

}  // namespace ex
