#pragma once

// Configuration for the oracle checker and benchmark harness, loaded from
// harness/thresholds.json. The file is the single source of truth for
// tolerances, correctness cases, benchmark defaults and acceptance thresholds.

#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "checker.hpp"

namespace minigemm::scaffold {

class ConfigError : public std::runtime_error {
 public:
  explicit ConfigError(const std::string& message) : std::runtime_error(message) {}
};

struct BenchmarkConfig {
  int warmup = 3;
  int repetitions = 15;
  std::string precision = "float";  // "float", "double" or "both"
  std::optional<int> pin_core;      // null/absent = do not pin
  std::vector<Shape> sizes;
  Shape acceptance_case{512, 512, 512};
};

struct AcceptanceConfig {
  std::vector<std::string> required_labels;
  double peak_float_gflops = 0.0;
  double peak_double_gflops = 0.0;
  std::map<std::string, double> min_fraction_of_peak;  // keyed by required label
  double min_speedup_over_naive = 0.0;
  std::optional<double> max_relative_spread;  // null disables the spread gate
};

struct Config {
  int schema = 0;
  Tolerance tolerance_float;
  Tolerance tolerance_double;
  std::vector<Shape> correctness_cases;
  BenchmarkConfig benchmark;
  AcceptanceConfig acceptance;

  Tolerance tolerance_for(bool is_float) const { return is_float ? tolerance_float : tolerance_double; }
  double peak_gflops_for(bool is_float) const {
    return is_float ? acceptance.peak_float_gflops : acceptance.peak_double_gflops;
  }
};

// Loads and validates a thresholds JSON file. Throws ConfigError for schema
// problems and JsonError for malformed JSON; both name the offending field and
// position.
Config load_config(const std::string& path);

// Compiled-in defaults (set by CMake); empty string when not provided.
const char* default_config_path();
const char* build_type_string();

}  // namespace minigemm::scaffold
