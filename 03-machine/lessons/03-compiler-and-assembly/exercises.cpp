#include "exercises.hpp"

namespace ex {

bool overlaps([[maybe_unused]] std::span<const float> a, [[maybe_unused]] std::span<const float> b) {
  // YOUR TASK:
  throw std::logic_error("TODO: overlaps");
}

void add_disjoint([[maybe_unused]] float* out, [[maybe_unused]] const float* a,
                  [[maybe_unused]] const float* b, [[maybe_unused]] std::size_t n) {
  // YOUR TASK:
  throw std::logic_error("TODO: add_disjoint");
}

void add([[maybe_unused]] std::span<float> out, [[maybe_unused]] std::span<const float> a,
         [[maybe_unused]] std::span<const float> b) {
  // YOUR TASK:
  throw std::logic_error("TODO: add");
}

// Forces code to be generated here so you can find it with objdump.
template std::array<float, 8> lane_sums<8>(std::span<const float>);

Kind classify([[maybe_unused]] std::string_view line) {
  // YOUR TASK:
  throw std::logic_error("TODO: classify");
}

Mix instruction_mix([[maybe_unused]] std::string_view listing) {
  // YOUR TASK:
  throw std::logic_error("TODO: instruction_mix");
}

}  // namespace ex
