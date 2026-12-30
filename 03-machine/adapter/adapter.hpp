#pragma once

// Level 3 scaffold: the minimal integration contract between the oracle
// checker / benchmark harness and your minigemm implementation.
//
// This is NOT your library API. Design minigemm however you like (headers in
// include/minigemm/, sources in src/, your own tests in tests/); then expose
// each measured stage through the variant table in adapter/student_adapter.cpp.
//
// See docs/SCAFFOLD.md for the full narrative and worked example.

#include <span>
#include <stdexcept>
#include <string_view>

namespace minigemm_adapter {

// C = A * B, row-major, tightly packed, beta = 0 (overwrite C):
//   A: m x k, row stride k   (m*k elements)
//   B: k x n, row stride n   (k*n elements)
//   C: m x n, row stride n   (m*n elements)
//
// Guarantees made by the scaffold (oracle checker and benchmark harness):
//   * m >= 0, n >= 0, k >= 0.
//   * A, B and C are 64-byte aligned, non-null and pairwise non-overlapping,
//     even when a dimension is zero. Do not read beyond m*k / k*n elements or
//     write beyond m*n elements.
//   * C is pre-filled with quiet NaN before every correctness check (the
//     oracle checker and the benchmark's correctness gate). Write every one of
//     the m*n elements, including zeroing C when k == 0; do not accumulate
//     into C.
//   * Calls are single-threaded: the required acceptance times one call on the
//     calling thread. Do not start threads inside a variant; the optional
//     threading extension (after Module 04) is measured separately.
//
// Obligations:
//   * Return without touching memory you do not own when m, n or k is zero.
//   * Do not throw for valid inputs. Throwing not_implemented marks the variant
//     as PENDING; any other exception is a failure.
using GemmFloat = void (*)(int m, int n, int k, const float* a, const float* b, float* c);
using GemmDouble = void (*)(int m, int n, int k, const double* a, const double* b, double* c);

// One benchmarked stage. `name` is the label used in reports and thresholds;
// the benchmark acceptance requires the labels "naive", "blocked" and "simd".
struct Variant {
  std::string_view name;
  GemmFloat gemm_float;
  GemmDouble gemm_double;
};

// Thrown by an unfinished variant; the checker/harness reports it as PENDING
// rather than as a failure.
struct not_implemented : std::logic_error {
  using std::logic_error::logic_error;
};

// Implemented by the scaffold (adapter/oracle_adapter.cpp): a single variant
// named "oracle" that calls the reference GEMM. Used for self-tests.
std::span<const Variant> oracle_variants();

// YOU implement this in adapter/student_adapter.cpp. Return a non-empty,
// static-lifetime list of variants with unique names. Start with "naive"; add
// "blocked" and "simd" entries as you build those stages. The correctness
// checker accepts any set of variants; the benchmark acceptance requires all
// three labels.
std::span<const Variant> student_variants();

}  // namespace minigemm_adapter
