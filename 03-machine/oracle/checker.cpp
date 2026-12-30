#include "checker.hpp"

#include <algorithm>
#include <cstdio>
#include <exception>
#include <limits>
#include <type_traits>
#include <utility>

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

template <typename T>
CaseResult run_case(const minigemm_adapter::Variant& variant, const Shape& shape, Tolerance tolerance) {
  CaseResult result;
  result.shape = shape;
  const std::size_t a_count = element_count(shape.m, shape.k);
  const std::size_t b_count = element_count(shape.k, shape.n);
  const std::size_t c_count = element_count(shape.m, shape.n);

  AlignedBuffer<T> a(a_count);
  AlignedBuffer<T> b(b_count);
  AlignedBuffer<T> c(c_count);
  AlignedBuffer<T> reference(c_count);

  minigemm::oracle::fill_deterministic(a.data(), a_count, minigemm::oracle::kSeedA);
  minigemm::oracle::fill_deterministic(b.data(), b_count, minigemm::oracle::kSeedB);
  minigemm::oracle::gemm(shape.m, shape.n, shape.k, a.data(), b.data(), reference.data());

  std::fill(c.data(), c.data() + c_count, std::numeric_limits<T>::quiet_NaN());
  call_candidate(variant, shape.m, shape.n, shape.k, a.data(), b.data(), c.data());

  result.compare = compare_arrays(c.data(), reference.data(), c_count, tolerance);
  result.outcome = result.compare.ok() ? Outcome::pass : Outcome::fail;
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
