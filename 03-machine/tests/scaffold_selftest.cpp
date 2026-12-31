// Self-tests for the Level 3 scaffold itself: JSON parser/writer, oracle GEMM,
// tolerance comparison, variant checker, benchmark statistics and the
// thresholds file. These are independent of the student adapter, so
// `ctest -L scaffold` stays green while the assignment is still pending.

#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#include <unistd.h>

#include "adapter.hpp"
#include "bench_stats.hpp"
#include "checker.hpp"
#include "config.hpp"
#include "gemm_oracle.hpp"
#include "json.hpp"

namespace {

using namespace minigemm::scaffold;

int failures = 0;
int checks_run = 0;

void check(bool condition, const std::string& what) {
  ++checks_run;
  if (!condition) {
    ++failures;
    std::cerr << "FAIL: " << what << "\n";
  }
}

void section(const char* name) { std::cout << "[" << name << "]\n"; }

void wrong_float(int m, int n, int k, const float*, const float*, float* c) {
  (void)k;
  const std::size_t count = static_cast<std::size_t>(m) * static_cast<std::size_t>(n);
  for (std::size_t index = 0; index < count; ++index) c[index] = 0.0F;
}

void wrong_double(int m, int n, int k, const double*, const double*, double* c) {
  (void)k;
  const std::size_t count = static_cast<std::size_t>(m) * static_cast<std::size_t>(n);
  for (std::size_t index = 0; index < count; ++index) c[index] = 0.0;
}

void stub_float(int, int, int, const float*, const float*, float*) {
  throw minigemm_adapter::not_implemented("selftest stub");
}

void stub_double(int, int, int, const double*, const double*, double*) {
  throw minigemm_adapter::not_implemented("selftest stub");
}

// Right values, broken memory contract: each of these passes a value-only
// comparison. c[m*n] is one past the end, and is c[0] when C is empty.
template <typename T>
void writes_past_c(int m, int n, int k, const T* a, const T* b, T* c) {
  minigemm::oracle::gemm(m, n, k, a, b, c);
  c[element_count(m, n)] = T{0};
}

template <typename T>
void writes_before_c(int m, int n, int k, const T* a, const T* b, T* c) {
  minigemm::oracle::gemm(m, n, k, a, b, c);
  *(c - 1) = T{0};
}

template <typename T>
void reads_empty_inputs(int m, int n, int k, const T* a, const T* b, T* c) {
  minigemm::oracle::gemm(m, n, k, a, b, c);
  if (k != 0) return;
  for (std::size_t index = 0; index < element_count(m, n); ++index) c[index] += a[0] * b[0];
}

#if defined(__SANITIZE_ADDRESS__)
constexpr bool kAddressSanitizer = true;
#else
constexpr bool kAddressSanitizer = false;
#endif

bool nearly(double left, double right, double epsilon = 1e-12) { return std::abs(left - right) <= epsilon; }

void test_json() {
  section("json parser and writer");
  const JsonValue value =
      parse_json(R"json({"a": 1, "b": [true, null, "x\n\u00e9"], "c": {"d": -1.5e2}})json");
  check(value.is_object(), "root is an object");
  const JsonValue* a = value.find("a");
  check(a != nullptr && a->is_number() && a->number == 1.0, "integer member parses");
  const JsonValue* b = value.find("b");
  check(b != nullptr && b->is_array() && b->array.size() == 3, "array member has three entries");
  if (b != nullptr && b->array.size() == 3) {
    check(b->array[0].is_bool() && b->array[0].boolean, "boolean true parses");
    check(b->array[1].is_null(), "null parses");
    check(b->array[2].is_string() && b->array[2].string == std::string("x\n\xc3\xa9"),
          "escapes and \\u decode to UTF-8");
  }
  const JsonValue* c = value.find("c");
  check(c != nullptr && c->is_object(), "nested object parses");
  const JsonValue* d = c != nullptr ? c->find("d") : nullptr;
  check(d != nullptr && d->is_number() && nearly(d->number, -150.0), "negative exponent parses");

  bool threw = false;
  try {
    (void)parse_json("{");
  } catch (const JsonError&) {
    threw = true;
  }
  check(threw, "malformed JSON throws JsonError");
  threw = false;
  try {
    (void)parse_json("{\"a\": 1} trailing");
  } catch (const JsonError&) {
    threw = true;
  }
  check(threw, "trailing garbage throws JsonError");
  threw = false;
  try {
    (void)parse_json("{\"a\": 1, \"a\": 2}");
  } catch (const JsonError&) {
    threw = true;
  }
  check(threw, "duplicate object key throws JsonError");

  JsonValue object = JsonValue::from_object();
  object.object["text"] = JsonValue::from_string("quote \" and newline \n");
  object.object["n"] = JsonValue::from_number(2.5);
  object.object["list"] = JsonValue::from_array();
  object.object["list"].array.push_back(JsonValue::from_bool(true));
  object.object["nothing"] = JsonValue{};
  const JsonValue round_trip = parse_json(to_json(object));
  const JsonValue* text = round_trip.find("text");
  check(text != nullptr && text->is_string() && text->string == "quote \" and newline \n",
        "writer/parser round-trip string escaping");
  const JsonValue* number = round_trip.find("n");
  check(number != nullptr && number->is_number() && number->number == 2.5, "writer/parser round-trip number");
  const JsonValue* list = round_trip.find("list");
  check(list != nullptr && list->is_array() && list->array.size() == 1 && list->array[0].boolean,
        "writer/parser round-trip array");
  const JsonValue* nothing = round_trip.find("nothing");
  check(nothing != nullptr && nothing->is_null(), "writer/parser round-trip null");
}

void test_oracle() {
  section("oracle GEMM and deterministic inputs");
  const float a_float[] = {1.0F, 2.0F, 3.0F, 4.0F, 5.0F, 6.0F};      // 2 x 3
  const float b_float[] = {7.0F, 8.0F, 9.0F, 10.0F, 11.0F, 12.0F};  // 3 x 2
  float c_float[4] = {};
  minigemm::oracle::gemm(2, 2, 3, a_float, b_float, c_float);
  check(c_float[0] == 58.0F && c_float[1] == 64.0F && c_float[2] == 139.0F && c_float[3] == 154.0F,
        "float 2x2x3 hand-computed product");

  const double a_double[] = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0};
  const double b_double[] = {7.0, 8.0, 9.0, 10.0, 11.0, 12.0};
  double c_double[4] = {};
  minigemm::oracle::gemm(2, 2, 3, a_double, b_double, c_double);
  check(c_double[0] == 58.0 && c_double[1] == 64.0 && c_double[2] == 139.0 && c_double[3] == 154.0,
        "double 2x2x3 hand-computed product");

  float zero_fill[6] = {99.0F, 99.0F, 99.0F, 99.0F, 99.0F, 99.0F};
  minigemm::oracle::gemm(2, 3, 0, a_float, b_float, zero_fill);
  bool all_zero = true;
  for (const float value : zero_fill) all_zero = all_zero && value == 0.0F;
  check(all_zero, "k == 0 zero-fills C");

  float sentinel = 42.0F;
  minigemm::oracle::gemm(0, 3, 2, a_float, b_float, &sentinel);
  check(sentinel == 42.0F, "m == 0 writes nothing");
  minigemm::oracle::gemm(2, 0, 3, a_float, b_float, &sentinel);
  check(sentinel == 42.0F, "n == 0 writes nothing");

  float first[64];
  float second[64];
  minigemm::oracle::fill_deterministic(first, 64, minigemm::oracle::kSeedA);
  minigemm::oracle::fill_deterministic(second, 64, minigemm::oracle::kSeedA);
  check(std::memcmp(first, second, sizeof(first)) == 0, "fill_deterministic is reproducible");
  minigemm::oracle::fill_deterministic(second, 64, minigemm::oracle::kSeedB);
  check(std::memcmp(first, second, sizeof(first)) != 0, "different seeds give different inputs");
  bool in_range = true;
  for (const float value : first) in_range = in_range && value >= -1.0F && value < 1.0F;
  check(in_range, "deterministic inputs are in [-1, 1)");
}

void test_compare() {
  section("tolerance comparison");
  const Tolerance tolerance{1e-3, 1e-4};
  const double reference[] = {1.0, 0.0, -12.0};
  double got[] = {1.00005, 0.0005, -12.001};
  CompareResult result = compare_arrays(got, reference, 3, tolerance);
  check(result.ok() && result.mismatches == 0 && result.count == 3, "within tolerance passes");

  got[1] = 0.002;
  result = compare_arrays(got, reference, 3, tolerance);
  check(!result.ok() && result.mismatches == 1 && result.first_index == 1, "out-of-tolerance fails at index 1");
  check(result.first_error > 0.001 && nearly(result.first_tolerance, 0.001), "failure records error and bound");
  check(result.worst_ratio > 1.0, "worst ratio exceeds 1 on failure");

  const double nan_values[] = {std::numeric_limits<double>::quiet_NaN()};
  const double one = 1.0;
  check(!compare_arrays(nan_values, &one, 1, tolerance).ok(), "NaN in got fails");
  check(!compare_arrays(&one, nan_values, 1, tolerance).ok(), "NaN in ref fails");
  check(compare_arrays(got, reference, 0, tolerance).ok(), "empty range passes");
  check(compare_arrays(&one, &one, 1, Tolerance{0.0, 0.0}).ok(), "exact equality passes with zero tolerance");
}

void test_checker() {
  section("variant checker");
  const std::span<const minigemm_adapter::Variant> oracle_variants = minigemm_adapter::oracle_variants();
  check(!oracle_variants.empty(), "oracle adapter exposes a variant");
  if (oracle_variants.empty()) return;
  const Shape shapes[] = {{0, 0, 0}, {7, 5, 3}, {16, 16, 16}};
  const Tolerance float_tolerance{1e-3, 1e-4};
  const Tolerance double_tolerance{1e-9, 1e-10};
  const VariantCheck pass_float = check_variant(oracle_variants[0], true, shapes, float_tolerance);
  check(pass_float.outcome == Outcome::pass && pass_float.passed == 3 && pass_float.failed == 0,
        "oracle passes the float checker");
  const VariantCheck pass_double = check_variant(oracle_variants[0], false, shapes, double_tolerance);
  check(pass_double.outcome == Outcome::pass && pass_double.passed == 3, "oracle passes the double checker");

  const minigemm_adapter::Variant wrong{"wrong", &wrong_float, &wrong_double};
  const VariantCheck bad = check_variant(wrong, true, shapes, float_tolerance);
  check(bad.outcome == Outcome::fail && bad.passed == 1 && bad.failed == 2, "zero-filling variant fails");
  check(!bad.cases.empty() && !describe_case_result(bad.cases.back()).empty(), "failure description is non-empty");
  check(!summarize_check(bad, 1).empty(), "failure summary is non-empty");

  const minigemm_adapter::Variant stub{"stub", &stub_float, &stub_double};
  const VariantCheck pending = check_variant(stub, true, shapes, float_tolerance);
  check(pending.outcome == Outcome::pending && pending.pending == 1 && pending.cases.size() == 1 &&
            pending.cases_planned == 3,
        "not_implemented stops the check and is pending");
  check(std::string(outcome_name(pending.outcome)) == "pending", "outcome_name maps pending");
}

void test_memory_contract() {
  section("memory contract");
  if (kAddressSanitizer) {
    std::cout << "  skipped: under ASan these variants abort at the bad access, as intended\n";
    return;
  }
  const Shape shapes[] = {{0, 0, 0}, {0, 5, 3}, {5, 0, 3}, {5, 3, 0}, {7, 5, 3}};
  const Tolerance tolerance{1e-3, 1e-4};
  const minigemm_adapter::Variant past{"past", &writes_past_c<float>, &writes_past_c<double>};
  const minigemm_adapter::Variant before{"before", &writes_before_c<float>, &writes_before_c<double>};
  const minigemm_adapter::Variant reader{"reader", &reads_empty_inputs<float>, &reads_empty_inputs<double>};
  for (const bool is_float : {true, false}) {
    const VariantCheck after_end = check_variant(past, is_float, shapes, tolerance);
    check(after_end.failed == 5, "a write at c[m*n] fails every case, empty ones included");
    check(summarize_check(after_end, 1).find("outside C") != std::string::npos, "the stray write is named");
    const VariantCheck under = check_variant(before, is_float, shapes, tolerance);
    check(under.failed == 5, "a write before c[0] fails every case");
    const VariantCheck read = check_variant(reader, is_float, shapes, tolerance);
    check(read.passed == 4 && read.failed == 1, "using a[0] when k == 0 fails");
  }
}

void test_stats() {
  section("benchmark statistics");
  const Stats stats = compute_stats({1.0, 2.0, 3.0, 4.0});
  check(stats.count == 4, "count");
  check(nearly(stats.min, 1.0) && nearly(stats.max, 4.0), "min/max");
  check(nearly(stats.p25, 1.75) && nearly(stats.median, 2.5) && nearly(stats.p75, 3.25), "quartiles and median");
  check(nearly(stats.mean, 2.5), "mean");
  check(nearly(stats.stddev, std::sqrt(5.0 / 3.0)), "sample standard deviation");
  check(nearly(stats.relative_spread, 1.2), "relative spread");

  const Stats single = compute_stats({7.0});
  check(single.count == 1 && nearly(single.median, 7.0) && single.stddev == 0.0 && single.relative_spread == 0.0,
        "single sample has zero spread");
  bool threw = false;
  try {
    (void)compute_stats({});
  } catch (const std::invalid_argument&) {
    threw = true;
  }
  check(threw, "empty sample set throws");
}

void test_config() {
  section("thresholds configuration");
  const std::string path = default_config_path();
  check(!path.empty(), "compiled-in default config path is available");
  if (path.empty()) return;
  const Config config = load_config(path);
  check(config.schema == 1, "schema is 1");
  check(config.tolerance_float.atol >= 0.0 && config.tolerance_float.rtol >= 0.0 &&
            (config.tolerance_float.atol > 0.0 || config.tolerance_float.rtol > 0.0),
        "float tolerance is valid");
  check(config.tolerance_double.atol >= 0.0 && config.tolerance_double.rtol >= 0.0 &&
            (config.tolerance_double.atol > 0.0 || config.tolerance_double.rtol > 0.0),
        "double tolerance is valid");

  bool has_zero_case = false;
  bool has_large_case = false;
  for (const Shape& shape : config.correctness_cases) {
    if (shape.m == 0 || shape.n == 0 || shape.k == 0) has_zero_case = true;
    if (shape.m >= 512 && shape.n >= 512 && shape.k >= 512) has_large_case = true;
  }
  check(has_zero_case, "correctness cases include zero dimensions");
  check(has_large_case, "correctness cases include a large shape");
  check(config.benchmark.warmup >= 0 && config.benchmark.repetitions >= 1, "benchmark defaults are valid");
  check(!config.benchmark.sizes.empty(), "benchmark sizes are present");
  check(config.benchmark.acceptance_case.m >= 1 && config.benchmark.acceptance_case.n >= 1 &&
            config.benchmark.acceptance_case.k >= 1,
        "acceptance case is a positive shape");
  check(!config.acceptance.required_labels.empty(), "required benchmark labels are present");
  bool floors_complete = config.acceptance.min_fraction_of_peak.size() == config.acceptance.required_labels.size();
  for (const std::string& label : config.acceptance.required_labels) {
    const auto entry = config.acceptance.min_fraction_of_peak.find(label);
    floors_complete = floors_complete && entry != config.acceptance.min_fraction_of_peak.end() && entry->second >= 0.0;
  }
  check(floors_complete, "every required label has a non-negative floor");
  check(config.acceptance.peak_float_gflops > 0.0 && config.acceptance.peak_double_gflops > 0.0,
        "single-core peaks are positive");
  check(config.acceptance.min_speedup_over_naive > 0.0, "speedup floor is positive");
  if (config.acceptance.max_relative_spread.has_value()) {
    check(*config.acceptance.max_relative_spread >= 0.0, "spread limit is non-negative");
  }

  const std::filesystem::path temp_dir = std::filesystem::temp_directory_path();
  const std::string prefix = "minigemm_selftest_" + std::to_string(static_cast<long long>(::getpid()));

  const std::filesystem::path incomplete_path = temp_dir / (prefix + "_incomplete.json");
  {
    std::ofstream output(incomplete_path);
    output << "{\"schema\": 1}";
  }
  bool threw = false;
  try {
    (void)load_config(incomplete_path.string());
  } catch (const ConfigError&) {
    threw = true;
  }
  check(threw, "incomplete config throws ConfigError");
  std::filesystem::remove(incomplete_path);

  const std::filesystem::path malformed_path = temp_dir / (prefix + "_malformed.json");
  {
    std::ofstream output(malformed_path);
    output << "{";
  }
  threw = false;
  try {
    (void)load_config(malformed_path.string());
  } catch (const JsonError&) {
    threw = true;
  }
  check(threw, "malformed config throws JsonError");
  std::filesystem::remove(malformed_path);

  threw = false;
  try {
    (void)load_config((temp_dir / (prefix + "_missing.json")).string());
  } catch (const ConfigError&) {
    threw = true;
  }
  check(threw, "missing config throws ConfigError");
}

}  // namespace

int main() {
  std::cout << "minigemm scaffold selftest\n";
  test_json();
  test_oracle();
  test_compare();
  test_checker();
  test_memory_contract();
  test_stats();
  test_config();
  if (failures == 0) {
    std::cout << "\nAll " << checks_run << " checks passed\n";
    return 0;
  }
  std::cerr << "\n" << failures << " of " << checks_run << " checks FAILED\n";
  return 1;
}
