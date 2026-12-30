// YOUR ENTRY POINT.
//
// Wire your minigemm stages into the scaffold here. The checker and benchmark
// harness only know about the contract in adapter.hpp; your library API, file
// layout and kernel design are entirely yours.
//
// Suggested path:
//   1. Implement the naive kernel in src/ (and a header in include/minigemm/).
//   2. Replace the throwing `naive` functions below with calls into it, then
//      run `minigemm_oracle_check --candidate student`.
//   3. Add a `blocked` entry to kVariants when the cache-blocked stage exists,
//      and a `simd` entry for the register-blocked SIMD stage.
//
// The benchmark acceptance requires the labels "naive", "blocked" and "simd".
// See docs/SCAFFOLD.md for the contract, example wiring and thresholds.

#include "adapter.hpp"

namespace minigemm_adapter {
namespace {

// --- naive stage (stub) -----------------------------------------------------
// Replace these bodies with calls into your implementation.
void naive_float(int, int, int, const float*, const float*, float*) {
  throw not_implemented("student adapter: the 'naive' stage is not implemented yet");
}

void naive_double(int, int, int, const double*, const double*, double*) {
  throw not_implemented("student adapter: the 'naive' stage is not implemented yet");
}

// Add `blocked_float` / `blocked_double` and `simd_float` / `simd_double`
// functions here, plus matching entries in kVariants below.

const Variant kVariants[] = {
    {"naive", &naive_float, &naive_double},
    // {"blocked", &blocked_float, &blocked_double},
    // {"simd", &simd_float, &simd_double},
};

}  // namespace

std::span<const Variant> student_variants() { return kVariants; }

}  // namespace minigemm_adapter
