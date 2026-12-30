#include "config.hpp"

#include <cmath>
#include <fstream>
#include <set>
#include <sstream>
#include <string_view>

#include "json.hpp"

#ifndef MINIGEMM_DEFAULT_CONFIG_PATH
#define MINIGEMM_DEFAULT_CONFIG_PATH ""
#endif

#ifndef MINIGEMM_BUILD_TYPE
#define MINIGEMM_BUILD_TYPE ""
#endif

namespace minigemm::scaffold {
namespace {

[[noreturn]] void config_fail(const std::string& path, const std::string& field, const std::string& what) {
  throw ConfigError(path + ": " + field + ": " + what);
}

const JsonValue& get_member(const JsonValue& parent, const std::string& path, std::string_view parent_field,
                            std::string_view key) {
  const std::string field = parent_field.empty() ? std::string(key) : std::string(parent_field) + "." + std::string(key);
  if (!parent.is_object()) {
    config_fail(path, parent_field.empty() ? std::string("<root>") : std::string(parent_field), "must be an object");
  }
  const JsonValue* value = parent.find(key);
  if (value == nullptr) config_fail(path, field, "required key is missing");
  return *value;
}

double get_number(const JsonValue& value, const std::string& path, const std::string& field) {
  if (!value.is_number()) config_fail(path, field, "must be a number");
  return value.number;
}

int get_int(const JsonValue& value, const std::string& path, const std::string& field) {
  const double number = get_number(value, path, field);
  if (number != std::floor(number)) config_fail(path, field, "must be an integer");
  if (number < -2147483648.0 || number > 2147483647.0) config_fail(path, field, "is outside the int range");
  return static_cast<int>(number);
}

std::string get_string(const JsonValue& value, const std::string& path, const std::string& field) {
  if (!value.is_string()) config_fail(path, field, "must be a string");
  return value.string;
}

Tolerance parse_tolerance(const JsonValue& value, const std::string& path, const std::string& field) {
  if (!value.is_object()) config_fail(path, field, "must be an object with \"atol\" and \"rtol\"");
  Tolerance tolerance;
  tolerance.atol = get_number(get_member(value, path, field, "atol"), path, field + ".atol");
  tolerance.rtol = get_number(get_member(value, path, field, "rtol"), path, field + ".rtol");
  if (tolerance.atol < 0.0 || tolerance.rtol < 0.0) config_fail(path, field, "atol and rtol must be >= 0");
  if (tolerance.atol == 0.0 && tolerance.rtol == 0.0) config_fail(path, field, "atol and rtol cannot both be zero");
  return tolerance;
}

Shape parse_shape(const JsonValue& value, const std::string& path, const std::string& field, bool allow_zero) {
  if (!value.is_object()) config_fail(path, field, "must be an object with \"m\", \"n\" and \"k\"");
  Shape shape;
  shape.m = get_int(get_member(value, path, field, "m"), path, field + ".m");
  shape.n = get_int(get_member(value, path, field, "n"), path, field + ".n");
  shape.k = get_int(get_member(value, path, field, "k"), path, field + ".k");
  if (shape.m < 0 || shape.n < 0 || shape.k < 0) config_fail(path, field, "dimensions must be >= 0");
  if (!allow_zero && (shape.m == 0 || shape.n == 0 || shape.k == 0)) {
    config_fail(path, field, "benchmark shapes must have m, n, k >= 1");
  }
  return shape;
}

std::vector<Shape> parse_shape_list(const JsonValue& value, const std::string& path, const std::string& field,
                                    bool allow_zero) {
  if (!value.is_array()) config_fail(path, field, "must be an array of shapes");
  if (value.array.empty()) config_fail(path, field, "must contain at least one shape");
  std::vector<Shape> shapes;
  shapes.reserve(value.array.size());
  for (std::size_t index = 0; index < value.array.size(); ++index) {
    shapes.push_back(parse_shape(value.array[index], path, field + "[" + std::to_string(index) + "]", allow_zero));
  }
  return shapes;
}

std::vector<std::string> parse_required_labels(const JsonValue& value, const std::string& path, const std::string& field) {
  if (!value.is_array()) config_fail(path, field, "must be an array of label strings");
  if (value.array.empty()) config_fail(path, field, "must name at least one required label");
  std::vector<std::string> labels;
  std::set<std::string> seen;
  for (std::size_t index = 0; index < value.array.size(); ++index) {
    const JsonValue& item = value.array[index];
    const std::string item_field = field + "[" + std::to_string(index) + "]";
    if (!item.is_string()) config_fail(path, item_field, "must be a string");
    if (item.string.empty()) config_fail(path, item_field, "label must not be empty");
    if (!seen.insert(item.string).second) config_fail(path, item_field, "duplicate label '" + item.string + "'");
    labels.push_back(item.string);
  }
  return labels;
}

bool is_supported_precision(const std::string& precision) {
  return precision == "float" || precision == "double" || precision == "both";
}

}  // namespace

Config load_config(const std::string& path) {
  std::ifstream input(path);
  if (!input) throw ConfigError(path + ": cannot open config file");
  std::ostringstream text;
  text << input.rdbuf();
  if (input.bad()) throw ConfigError(path + ": failed while reading config file");

  const JsonValue root = parse_json(text.str(), path);
  if (!root.is_object()) config_fail(path, "<root>", "must be an object");

  Config config;
  config.schema = get_int(get_member(root, path, "", "schema"), path, "schema");
  if (config.schema != 1) {
    config_fail(path, "schema", "unsupported schema " + std::to_string(config.schema) + " (expected 1)");
  }

  const JsonValue& tolerances = get_member(root, path, "", "tolerances");
  config.tolerance_float =
      parse_tolerance(get_member(tolerances, path, "tolerances", "float"), path, "tolerances.float");
  config.tolerance_double =
      parse_tolerance(get_member(tolerances, path, "tolerances", "double"), path, "tolerances.double");

  const JsonValue& correctness = get_member(root, path, "", "correctness");
  config.correctness_cases = parse_shape_list(get_member(correctness, path, "correctness", "cases"), path,
                                              "correctness.cases", true);

  const JsonValue& benchmark = get_member(root, path, "", "benchmark");
  if (!benchmark.is_object()) config_fail(path, "benchmark", "must be an object");
  config.benchmark.warmup = get_int(get_member(benchmark, path, "benchmark", "warmup"), path, "benchmark.warmup");
  if (config.benchmark.warmup < 0) config_fail(path, "benchmark.warmup", "must be >= 0");
  config.benchmark.repetitions =
      get_int(get_member(benchmark, path, "benchmark", "repetitions"), path, "benchmark.repetitions");
  if (config.benchmark.repetitions < 1) config_fail(path, "benchmark.repetitions", "must be >= 1");
  config.benchmark.precision =
      get_string(get_member(benchmark, path, "benchmark", "precision"), path, "benchmark.precision");
  if (!is_supported_precision(config.benchmark.precision)) {
    config_fail(path, "benchmark.precision", "must be \"float\", \"double\" or \"both\"");
  }
  const JsonValue& pin_core = get_member(benchmark, path, "benchmark", "pin_core");
  if (pin_core.is_null()) {
    config.benchmark.pin_core.reset();
  } else {
    const int core = get_int(pin_core, path, "benchmark.pin_core");
    if (core < 0) config_fail(path, "benchmark.pin_core", "must be >= 0 or null");
    config.benchmark.pin_core = core;
  }
  config.benchmark.sizes =
      parse_shape_list(get_member(benchmark, path, "benchmark", "sizes"), path, "benchmark.sizes", false);
  config.benchmark.acceptance_case = parse_shape(get_member(benchmark, path, "benchmark", "acceptance_case"), path,
                                                 "benchmark.acceptance_case", false);

  const JsonValue& acceptance = get_member(root, path, "", "acceptance");
  if (!acceptance.is_object()) config_fail(path, "acceptance", "must be an object");
  config.acceptance.required_labels = parse_required_labels(
      get_member(acceptance, path, "acceptance", "required_labels"), path, "acceptance.required_labels");

  const JsonValue& peaks = get_member(acceptance, path, "acceptance", "single_core_peak_gflops");
  if (!peaks.is_object()) config_fail(path, "acceptance.single_core_peak_gflops", "must be an object with \"float\" and \"double\"");
  config.acceptance.peak_float_gflops =
      get_number(get_member(peaks, path, "acceptance.single_core_peak_gflops", "float"), path,
                 "acceptance.single_core_peak_gflops.float");
  config.acceptance.peak_double_gflops =
      get_number(get_member(peaks, path, "acceptance.single_core_peak_gflops", "double"), path,
                 "acceptance.single_core_peak_gflops.double");
  if (config.acceptance.peak_float_gflops <= 0.0 || config.acceptance.peak_double_gflops <= 0.0) {
    config_fail(path, "acceptance.single_core_peak_gflops", "peaks must be > 0");
  }

  const JsonValue& floors = get_member(acceptance, path, "acceptance", "min_fraction_of_peak");
  if (!floors.is_object()) config_fail(path, "acceptance.min_fraction_of_peak", "must be an object keyed by required label");
  bool has_naive = false;
  for (const std::string& label : config.acceptance.required_labels) {
    if (label == "naive") has_naive = true;
    const std::string field = "acceptance.min_fraction_of_peak." + label;
    const double fraction = get_number(get_member(floors, path, "acceptance.min_fraction_of_peak", label), path, field);
    if (fraction < 0.0) config_fail(path, field, "must be >= 0");
    config.acceptance.min_fraction_of_peak[label] = fraction;
  }
  if (!has_naive) {
    config_fail(path, "acceptance.required_labels", "must include \"naive\" (needed for the speedup check)");
  }
  config.acceptance.min_speedup_over_naive =
      get_number(get_member(acceptance, path, "acceptance", "min_speedup_over_naive"), path,
                 "acceptance.min_speedup_over_naive");
  if (config.acceptance.min_speedup_over_naive <= 0.0) {
    config_fail(path, "acceptance.min_speedup_over_naive", "must be > 0");
  }
  const JsonValue& spread =
      get_member(acceptance, path, "acceptance", "max_relative_spread");
  if (spread.is_null()) {
    config.acceptance.max_relative_spread.reset();
  } else {
    const double value = get_number(spread, path, "acceptance.max_relative_spread");
    if (value < 0.0) config_fail(path, "acceptance.max_relative_spread", "must be >= 0 or null");
    config.acceptance.max_relative_spread = value;
  }

  return config;
}

const char* default_config_path() { return MINIGEMM_DEFAULT_CONFIG_PATH; }

const char* build_type_string() {
  static constexpr const char* kBuildType = MINIGEMM_BUILD_TYPE;
  return kBuildType[0] == '\0' ? "unknown" : kBuildType;
}

}  // namespace minigemm::scaffold
