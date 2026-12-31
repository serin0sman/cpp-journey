#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <new>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <vector>

namespace ex {

// ---- 1. Addresses as numbers (define these in exercises.cpp) -----------------

// Is the address of p a multiple of alignment? (alignment > 0)
bool is_aligned(const void* p, std::size_t alignment);

// Number of the cache line that holds *p: address / line_size.
std::uintptr_t cache_line_of(const void* p, std::size_t line_size = 64);

// ---- 2. Layout ---------------------------------------------------------------

// YOUR TASK: reorder the members so that sizeof(Sample) is as small as it can be.
struct Sample {
  char tag{};
  double weight{};
  char flag{};
  int count{};
};

// YOUR TASK: make every Tally start on a 64-byte boundary.
struct Tally {
  long value{};
};

// ---- 3. Aligned memory that frees itself -------------------------------------

struct AlignedDelete {
  std::size_t alignment{alignof(std::max_align_t)};

  void operator()([[maybe_unused]] void* p) const noexcept {
    // YOUR TASK: free memory obtained from the aligned ::operator new.
  }
};

template <class T>
using AlignedArray = std::unique_ptr<T[], AlignedDelete>;

// `count` zeroed elements whose first one is `alignment`-byte aligned.
// `alignment` is a power of two, at least alignof(T).
template <class T>
AlignedArray<T> make_aligned([[maybe_unused]] std::size_t count,
                             [[maybe_unused]] std::size_t alignment = 64) {
  static_assert(std::is_arithmetic_v<T>, "numbers only: no destructors are run for you");
  // YOUR TASK:
  throw std::logic_error("TODO: make_aligned");
}

// ---- 4. A view with a stride (define the TODO members in exercises.cpp) ------

// rows x cols ints inside `data`; row r starts at element r * stride.
class GridView {
 public:
  // std::invalid_argument if stride < cols, or if data is too short to hold
  // the last element of the last row.
  GridView(std::span<int> data, std::size_t rows, std::size_t cols, std::size_t stride);

  std::size_t rows() const noexcept { return rows_; }
  std::size_t cols() const noexcept { return cols_; }
  std::size_t stride() const noexcept { return stride_; }

  // std::out_of_range if (r, c) is outside the view.
  int& operator()(std::size_t r, std::size_t c) const;

  // The height x width view whose top-left corner is (r0, c0). Shares memory.
  // std::out_of_range if it does not fit inside this view.
  GridView block(std::size_t r0, std::size_t c0, std::size_t height, std::size_t width) const;

 private:
  std::span<int> data_;
  std::size_t rows_;
  std::size_t cols_;
  std::size_t stride_;
};

// ---- 5. Walk memory in order -------------------------------------------------

// Grid provides rows(), cols() and operator()(r, c).
// Returns cols() sums. Reads each element exactly once, in row-major order.
template <class Grid>
std::vector<long> column_sums([[maybe_unused]] const Grid& grid) {
  // YOUR TASK:
  throw std::logic_error("TODO: column_sums");
}

}  // namespace ex
