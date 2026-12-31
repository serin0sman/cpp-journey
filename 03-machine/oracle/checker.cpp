#include "checker.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <exception>
#include <limits>
#include <type_traits>
#include <utility>

#include <sanitizer/asan_interface.h>  // the macros do nothing in non-ASan builds

#include "aligned_buffer.hpp"
#include "gemm_oracle.hpp"

namespace minigemm::scaffold {
namespace {

std::string format_double(double value) {
  char buffer[64];
  std::snprintf(buffer, sizeof(buffer), "%.6g", value);
  return buffer;
}

template <typename T>
void call_candidate(const minigemm_adapter::Variant& variant, int m, int n, int k, const T* a, const T* b, T* c) {
  if constexpr (std::is_same_v<T, float>) {
    variant.gemm_float(m, n, k, a, b, c);
  } else {
    variant.gemm_double(m, n, k, a, b, c);
  }
}

// An operand of exactly `count` elements with a guard zone on either side, so a
// variant that strays outside it is caught, also when count == 0. A stray write
// changes a zone. A stray read returns `fill`: NaN for the inputs, which then
// shows up in C. ASan builds stop at the faulting instruction instead.
template <typename T>
class GuardedBuffer {
 public:
  GuardedBuffer(std::size_t count, T fill) : count_(count), fill_(fill), storage_(count + 2 * kGuard) {
    std::fill_n(storage_.data(), storage_.size(), fill);
    ASAN_POISON_MEMORY_REGION(storage_.data(), kGuardBytes);
    ASAN_POISON_MEMORY_REGION(data() + count_, kGuardBytes);
  }

  ~GuardedBuffer() { unpoison(); }

  GuardedBuffer(const GuardedBuffer&) = delete;
  GuardedBuffer& operator=(const GuardedBuffer&) = delete;

  T* data() noexcept { return storage_.data() + kGuard; }

  // Call after the variant has returned: true if both zones are untouched.
  bool guards_intact() {
    unpoison();
    return holds_fill(storage_.data()) && holds_fill(data() + count_);
  }

 private:
  static constexpr std::size_t kGuardBytes = AlignedBuffer<T>::kAlignment;  // keeps data() aligned
  static constexpr std::size_t kGuard = kGuardBytes / sizeof(T);

  void unpoison() { ASAN_UNPOISON_MEMORY_REGION(storage_.data(), storage_.size() * sizeof(T)); }

  bool holds_fill(const T* zone) const {
    for (std::size_t index = 0; index < kGuard; ++index) {
      if (std::memcmp(zone + index, &fill_, sizeof(T)) != 0) return false;
    }
    return true;
  }

  std::size_t count_;
  T fill_;
  AlignedBuffer<T> storage_;
};

template <typename T>
CaseResult run_case(const minigemm_adapter::Variant& variant, const Shape& shape, Tolerance tolerance) {
  CaseResult result;
  result.shape = shape;
  const std::size_t a_count = element_count(shape.m, shape.k);
  const std::size_t b_count = element_count(shape.k, shape.n);
  const std::size_t c_count = element_count(shape.m, shape.n);

  // Inputs lie in [-1, 1), so no correct product comes near the guard value of C.
  constexpr T kInputGuard = std::numeric_limits<T>::quiet_NaN();
  constexpr T kOutputGuard = static_cast<T>(-1.2345e30);

  GuardedBuffer<T> a(a_count, kInputGuard);
  GuardedBuffer<T> b(b_count, kInputGuard);
  GuardedBuffer<T> c(c_count, kOutputGuard);
  AlignedBuffer<T> reference(c_count);

  minigemm::oracle::fill_deterministic(a.data(), a_count, minigemm::oracle::kSeedA);
  minigemm::oracle::fill_deterministic(b.data(), b_count, minigemm::oracle::kSeedB);
  minigemm::oracle::gemm(shape.m, shape.n, shape.k, a.data(), b.data(), reference.data());

  std::fill(c.data(), c.data() + c_count, std::numeric_limits<T>::quiet_NaN());
  call_candidate(variant, shape.m, shape.n, shape.k, a.data(), b.data(), c.data());

  const bool c_intact = c.guards_intact();
  const bool a_intact = a.guards_intact();
  const bool b_intact = b.guards_intact();
  result.compare = compare_arrays(c.data(), reference.data(), c_count, tolerance);
  if (!c_intact) {
    result.message = "wrote outside C (before c[0], or at c[m*n] or beyond)";
  } else if (!a_intact || !b_intact) {
    result.message = "wrote outside A or B";
  }
  result.outcome = result.compare.ok() && result.message.empty() ? Outcome::pass : Outcome::fail;
  return result;
}

}  // namespace

std::string shape_string(const Shape& shape) {
  return std::to_string(shape.m) + "x" + std::to_string(shape.n) + "x" + std::to_string(shape.k);
}

std::size_t element_count(int rows, int cols) {
  return static_cast<std::size_t>(rows) * static_cast<std::size_t>(cols);
}

const char* outcome_name(Outcome outcome) {
  switch (outcome) {
    case Outcome::pass: return "pass";
    case Outcome::fail: return "fail";
    case Outcome::pending: return "pending";
  }
  return "unknown";
}

VariantCheck check_variant(const minigemm_adapter::Variant& variant, bool is_float, std::span<const Shape> shapes,
                           Tolerance tolerance) {
  VariantCheck check;
  check.cases_planned = shapes.size();
  for (const Shape& shape : shapes) {
    try {
      CaseResult result = is_float ? run_case<float>(variant, shape, tolerance)
                                   : run_case<double>(variant, shape, tolerance);
      if (result.outcome == Outcome::pass) {
        ++check.passed;
      } else {
        ++check.failed;
      }
      check.cases.push_back(std::move(result));
    } catch (const minigemm_adapter::not_implemented& error) {
      CaseResult result;
      result.shape = shape;
      result.outcome = Outcome::pending;
      result.message = std::string("adapter threw not_implemented: ") + error.what();
      check.cases.push_back(std::move(result));
      ++check.pending;
      check.outcome = check.failed > 0 ? Outcome::fail : Outcome::pending;
      return check;
    } catch (const std::exception& error) {
      CaseResult result;
      result.shape = shape;
      result.outcome = Outcome::fail;
      result.message = std::string("exception during case: ") + error.what();
      check.cases.push_back(std::move(result));
      ++check.failed;
      check.outcome = Outcome::fail;
      return check;
    } catch (...) {
      CaseResult result;
      result.shape = shape;
      result.outcome = Outcome::fail;
      result.message = "unknown exception during case";
      check.cases.push_back(std::move(result));
      ++check.failed;
      check.outcome = Outcome::fail;
      return check;
    }
  }
  check.outcome = check.failed > 0 ? Outcome::fail : Outcome::pass;
  return check;
}

std::string describe_case_result(const CaseResult& result) {
  std::string text = shape_string(result.shape) + ": ";
  if (result.outcome == Outcome::pass) return text + "pass";
  if (!result.message.empty()) return text + result.message;
  const CompareResult& compare = result.compare;
  text += std::to_string(compare.mismatches) + "/" + std::to_string(compare.count) + " elements outside tolerance";
  if (compare.count > 0) {
    text += "; first at index " + std::to_string(compare.first_index) + ": got " + format_double(compare.first_got) +
            ", ref " + format_double(compare.first_ref) + ", |error| " + format_double(compare.first_error) +
            ", tolerance " + format_double(compare.first_tolerance) + "; worst |error| " +
            format_double(compare.worst_error);
  }
  return text;
}

std::string summarize_check(const VariantCheck& check, std::size_t max_cases) {
  std::string text;
  std::size_t shown = 0;
  std::size_t hidden = 0;
  for (const CaseResult& result : check.cases) {
    if (result.outcome == Outcome::pass) continue;
    if (shown < max_cases) {
      if (!text.empty()) text += "; ";
      text += describe_case_result(result);
      ++shown;
    } else {
      ++hidden;
    }
  }
  if (hidden > 0) text += "; ... (+" + std::to_string(hidden) + " more)";
  const std::size_t not_run = check.cases_planned > check.cases.size() ? check.cases_planned - check.cases.size() : 0;
  if (not_run > 0) {
    if (!text.empty()) text += "; ";
    text += std::to_string(not_run) + " later case(s) not run";
  }
  return text;
}

}  // namespace minigemm::scaffold
