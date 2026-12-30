#pragma once

// 64-byte aligned fixed-size buffer used for every operand the scaffold hands
// to a candidate. Allocates at least one element so data() is always non-null,
// even for empty operands.

#include <cstddef>
#include <new>

namespace minigemm::scaffold {

template <typename T>
class AlignedBuffer {
 public:
  static constexpr std::size_t kAlignment = 64;

  explicit AlignedBuffer(std::size_t count) : count_(count) {
    const std::size_t allocation_count = count == 0 ? 1 : count;
    data_ = static_cast<T*>(::operator new(allocation_count * sizeof(T), std::align_val_t{kAlignment}));
  }

  ~AlignedBuffer() { ::operator delete(static_cast<void*>(data_), std::align_val_t{kAlignment}); }

  AlignedBuffer(const AlignedBuffer&) = delete;
  AlignedBuffer& operator=(const AlignedBuffer&) = delete;

  T* data() noexcept { return data_; }
  const T* data() const noexcept { return data_; }
  std::size_t size() const noexcept { return count_; }

 private:
  T* data_ = nullptr;
  std::size_t count_ = 0;
};

}  // namespace minigemm::scaffold
