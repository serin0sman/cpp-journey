#include "exercises.hpp"

namespace ex {

bool is_aligned([[maybe_unused]] const void* p, [[maybe_unused]] std::size_t alignment) {
  // YOUR TASK:
  throw std::logic_error("TODO: is_aligned");
}

std::uintptr_t cache_line_of([[maybe_unused]] const void* p,
                             [[maybe_unused]] std::size_t line_size) {
  // YOUR TASK:
  throw std::logic_error("TODO: cache_line_of");
}

GridView::GridView(std::span<int> data, std::size_t rows, std::size_t cols, std::size_t stride)
    : data_(data), rows_(rows), cols_(cols), stride_(stride) {
  // YOUR TASK: reject bad shapes.
  throw std::logic_error("TODO: GridView constructor");
}

int& GridView::operator()([[maybe_unused]] std::size_t r, [[maybe_unused]] std::size_t c) const {
  // YOUR TASK:
  throw std::logic_error("TODO: GridView::operator()");
}

GridView GridView::block([[maybe_unused]] std::size_t r0, [[maybe_unused]] std::size_t c0,
                         [[maybe_unused]] std::size_t height,
                         [[maybe_unused]] std::size_t width) const {
  // YOUR TASK:
  throw std::logic_error("TODO: GridView::block");
}

}  // namespace ex
