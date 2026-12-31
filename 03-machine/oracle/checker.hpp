#pragma once

// Correctness oracle plumbing: element-wise tolerance comparison and a
// deterministic checker that runs a candidate variant over a list of shapes
// against the reference GEMM in oracle/gemm_oracle.hpp.

#include <cmath>
#include <cstddef>
#include <limits>
#include <span>
#include <string>
#include <vector>

#include "adapter.hpp"

namespace minigemm::scaffold {

// Element-wise tolerance: an element passes when
//   |got - ref| <= atol + rtol * |ref|.
struct Tolerance {
  double atol = 0.0;
  double rtol = 0.0;
};

struct Shape {
  int m = 0;
  int n = 0;
  int k = 0;
};

std::string shape_string(const Shape& shape);

// Element count for a row-major rows x cols operand. Shapes are validated by
// config loading and are small enough that the product fits in size_t.
std::size_t element_count(int rows, int cols);

struct CompareResult {
  std::size_t count = 0;
  std::size_t mismatches = 0;
  std::size_t first_index = 0;
  double first_got = 0.0;
  double first_ref = 0.0;
  double first_error = 0.0;
  double first_tolerance = 0.0;
  double worst_error = 0.0;
  double worst_ratio = 0.0;  // max |got-ref| / tolerance; may be +inf

  bool ok() const noexcept { return mismatches == 0; }
};

// Compares `count` elements. NaN in `got` or `ref` always fails. An empty
// range passes.
template <typename T>
CompareResult compare_arrays(const T* got, const T* ref, std::size_t count, Tolerance tolerance) {
  CompareResult result;
  result.count = count;
  const auto update_worst = [](double& worst, double value) {
    if (std::isnan(value)) {
      worst = value;
      return;
    }
    if (std::isnan(worst) || value > worst) worst = value;
  };
  for (std::size_t index = 0; index < count; ++index) {
    const double got_value = static_cast<double>(got[index]);
    const double ref_value = static_cast<double>(ref[index]);
    const double error = std::abs(got_value - ref_value);
    const double bound = tolerance.atol + tolerance.rtol * std::abs(ref_value);
    const double ratio = bound > 0.0 ? error / bound : (error == 0.0 ? 0.0 : std::numeric_limits<double>::infinity());
    update_worst(result.worst_error, error);
    update_worst(result.worst_ratio, ratio);
    if (!(error <= bound)) {
      if (result.mismatches == 0) {
        result.first_index = index;
        result.first_got = got_value;
        result.first_ref = ref_value;
        result.first_error = error;
        result.first_tolerance = bound;
      }
      ++result.mismatches;
    }
  }
  return result;
}

enum class Outcome { pass, fail, pending };

const char* outcome_name(Outcome outcome);

struct CaseResult {
  Shape shape;
  Outcome outcome = Outcome::pass;
  CompareResult compare;
  std::string message;  // set for pending or exception cases
};

struct VariantCheck {
  std::vector<CaseResult> cases;  // executed cases, in config order
  Outcome outcome = Outcome::pass;
  std::size_t cases_planned = 0;
  std::size_t passed = 0;
  std::size_t failed = 0;
  std::size_t pending = 0;
};

// Runs `shapes` in order against the oracle for one variant and precision.
//   * A mismatch records a failed case and continues.
//   * not_implemented records a pending case and stops (later cases not run).
//   * Any other exception records a failed case and stops.
//   * The oracle reference is computed from pristine inputs before the
//     candidate is called; C is filled with NaN first so unwritten elements and
//     beta=1 accumulation are caught.
//   * A, B and C are fenced by guard zones, also when empty: a write outside an
//     operand fails the case, and so does a result that used a value read from
//     outside A or B. ASan builds abort on any such read or write.
VariantCheck check_variant(const minigemm_adapter::Variant& variant, bool is_float,
                           std::span<const Shape> shapes, Tolerance tolerance);

// Human-readable one-line description for a non-passing case.
std::string describe_case_result(const CaseResult& result);

// Joins up to `max_cases` non-passing case descriptions for reports/gates.
std::string summarize_check(const VariantCheck& check, std::size_t max_cases = 3);

}  // namespace minigemm::scaffold
