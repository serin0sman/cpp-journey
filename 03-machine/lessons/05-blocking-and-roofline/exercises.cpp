#include "exercises.hpp"

namespace ex {

Cost triad_cost([[maybe_unused]] std::size_t n) {
  // YOUR TASK:
  throw std::logic_error("TODO: triad_cost");
}

Cost gemv_cost([[maybe_unused]] std::size_t rows, [[maybe_unused]] std::size_t cols) {
  // YOUR TASK:
  throw std::logic_error("TODO: gemv_cost");
}

double intensity([[maybe_unused]] const Cost& cost) {
  // YOUR TASK:
  throw std::logic_error("TODO: intensity");
}

double attainable_gflops([[maybe_unused]] const Machine& machine,
                         [[maybe_unused]] double flops_per_byte) {
  // YOUR TASK:
  throw std::logic_error("TODO: attainable_gflops");
}

double ridge_intensity([[maybe_unused]] const Machine& machine) {
  // YOUR TASK:
  throw std::logic_error("TODO: ridge_intensity");
}

Bound bound_for([[maybe_unused]] const Machine& machine, [[maybe_unused]] double flops_per_byte) {
  // YOUR TASK:
  throw std::logic_error("TODO: bound_for");
}

std::size_t largest_tile([[maybe_unused]] std::size_t cache_bytes,
                         [[maybe_unused]] std::size_t element_bytes,
                         [[maybe_unused]] std::size_t tiles) {
  // YOUR TASK:
  throw std::logic_error("TODO: largest_tile");
}

}  // namespace ex
