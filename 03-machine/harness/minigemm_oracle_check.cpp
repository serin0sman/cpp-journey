// minigemm_oracle_check - deterministic correctness check of a candidate
// adapter against the reference GEMM across the edge-case matrix in
// harness/thresholds.json.
//
//   --candidate oracle|student   (default: student)
//   --precision float|double|both (default: both)
//   --config PATH                (default: harness/thresholds.json)
//   --verbose                    print every case, not just failures

#include <cstdio>
#include <cmath>
#include <exception>
#include <iostream>
#include <set>
#include <span>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "adapter.hpp"
#include "checker.hpp"
#include "config.hpp"

namespace {

using namespace minigemm::scaffold;

struct Options {
  std::string candidate = "student";
  std::string precision = "both";
  std::string config_path;
  bool verbose = false;
  bool help = false;
};

void print_usage(std::ostream& out) {
  out << "Usage: minigemm_oracle_check [options]\n"
      << "\n"
      << "Compares a candidate adapter against the reference GEMM across every\n"
      << "edge case in the thresholds file, for float and/or double, within the\n"
      << "configured tolerance: |got - ref| <= atol + rtol * |ref|.\n"
      << "\n"
      << "Options:\n"
      << "  --candidate oracle|student   Adapter to check (default: student)\n"
      << "  --precision float|double|both\n"
      << "                               Precision(s) to check (default: both)\n"
      << "  --config PATH                Thresholds file (default: harness/thresholds.json)\n"
      << "  --verbose                    Print every case, including passes\n"
      << "  -h, --help                   Show this help\n"
      << "\n"
      << "Exit codes: 0 = all checked variants passed; 1 = failure or pending;\n"
      << "            2 = usage or configuration error.\n"
      << "\n"
      << "The checker validates every variant your adapter exposes. It does not\n"
      << "require all benchmark labels; the benchmark acceptance does (see\n"
      << "docs/SCAFFOLD.md).\n";
}

bool read_value(std::string_view argument, std::string_view name, int& index, int argc, char** argv,
                std::string_view& value) {
  if (argument == name) {
    if (index + 1 >= argc) return false;
    value = argv[++index];
    return true;
  }
  const std::string prefix = std::string(name) + "=";
  if (argument.size() > prefix.size() && argument.substr(0, prefix.size()) == prefix) {
    value = argument.substr(prefix.size());
    return true;
  }
  return false;
}

bool parse_args(int argc, char** argv, Options& options, std::string& error) {
  for (int index = 1; index < argc; ++index) {
    const std::string_view argument(argv[index]);
    if (argument == "-h" || argument == "--help") {
      options.help = true;
    } else if (argument == "--verbose") {
      options.verbose = true;
    } else if (argument == "--candidate" || argument.rfind("--candidate=", 0) == 0) {
      std::string_view value;
      if (!read_value(argument, "--candidate", index, argc, argv, value)) {
        error = "--candidate requires a value (oracle or student)";
        return false;
      }
      options.candidate = std::string(value);
    } else if (argument == "--precision" || argument.rfind("--precision=", 0) == 0) {
      std::string_view value;
      if (!read_value(argument, "--precision", index, argc, argv, value)) {
        error = "--precision requires a value (float, double or both)";
        return false;
      }
      options.precision = std::string(value);
    } else if (argument == "--config" || argument.rfind("--config=", 0) == 0) {
      std::string_view value;
      if (!read_value(argument, "--config", index, argc, argv, value)) {
        error = "--config requires a path";
        return false;
      }
      options.config_path = std::string(value);
    } else {
      error = "unknown argument '" + std::string(argument) + "'";
      return false;
    }
  }
  if (options.help) return true;
  if (options.candidate != "oracle" && options.candidate != "student") {
    error = "--candidate must be 'oracle' or 'student' (got '" + options.candidate + "')";
    return false;
  }
  if (options.precision != "float" && options.precision != "double" && options.precision != "both") {
    error = "--precision must be 'float', 'double' or 'both' (got '" + options.precision + "')";
    return false;
  }
  return true;
}

bool validate_variants(std::span<const minigemm_adapter::Variant> variants, std::string& error) {
  if (variants.empty()) {
    error = "variant table is empty; expose at least one variant";
    return false;
  }
  std::set<std::string> seen;
  for (const minigemm_adapter::Variant& variant : variants) {
    if (variant.name.empty()) {
      error = "a variant has an empty label";
      return false;
    }
    if (variant.gemm_float == nullptr || variant.gemm_double == nullptr) {
      error = "variant '" + std::string(variant.name) + "' has a null function pointer";
      return false;
    }
    if (!seen.insert(std::string(variant.name)).second) {
      error = "duplicate variant label '" + std::string(variant.name) + "'";
      return false;
    }
  }
  return true;
}

std::string format_metric(double value, int digits = 6) {
  char buffer[64];
  std::snprintf(buffer, sizeof(buffer), "%.*g", digits, value);
  return buffer;
}

std::string join(const std::vector<std::string>& items, std::string_view separator) {
  std::string out;
  for (std::size_t index = 0; index < items.size(); ++index) {
    if (index > 0) out += separator;
    out += items[index];
  }
  return out;
}

void print_failure_details(const VariantCheck& check, bool verbose, std::size_t max_details = 5) {
  std::size_t shown = 0;
  std::size_t hidden = 0;
  for (const CaseResult& result : check.cases) {
    if (result.outcome == Outcome::pass) {
      if (verbose) std::cout << "           [ok]   " << describe_case_result(result) << "\n";
      continue;
    }
    if (verbose || shown < max_details) {
      std::cout << "           - " << describe_case_result(result) << "\n";
      ++shown;
    } else {
      ++hidden;
    }
  }
  if (hidden > 0) std::cout << "           - ... and " << hidden << " more failing case(s) (use --verbose)\n";
  const std::size_t not_run = check.cases_planned > check.cases.size() ? check.cases_planned - check.cases.size() : 0;
  if (not_run > 0) {
    std::cout << "           (" << not_run << " later case(s) not run)\n";
  }
}

}  // namespace

int main(int argc, char** argv) {
  Options options;
  std::string error;
  if (!parse_args(argc, argv, options, error)) {
    std::cerr << "error: " << error << "\n\n";
    print_usage(std::cerr);
    return 2;
  }
  if (options.help) {
    print_usage(std::cout);
    return 0;
  }

  try {
    const std::string config_path =
        options.config_path.empty() ? std::string(default_config_path()) : options.config_path;
    if (config_path.empty()) {
      std::cerr << "error: no default config path compiled in; pass --config PATH\n";
      return 2;
    }
    const Config config = load_config(config_path);
    const bool is_oracle = options.candidate == "oracle";
    const bool use_float = options.precision == "float" || options.precision == "both";
    const bool use_double = options.precision == "double" || options.precision == "both";

    const std::span<const minigemm_adapter::Variant> variants =
        is_oracle ? minigemm_adapter::oracle_variants() : minigemm_adapter::student_variants();
    if (!validate_variants(variants, error)) {
      std::cerr << "error: " << options.candidate << " adapter: " << error << " (see adapter/adapter.hpp)\n";
      return 1;
    }

    std::vector<std::string> variant_names;
    for (const minigemm_adapter::Variant& variant : variants) variant_names.push_back(std::string(variant.name));

    std::cout << "minigemm oracle check - Level 3 scaffold\n";
    std::cout << "  build:      " << build_type_string() << "\n";
    std::cout << "  config:     " << config_path << "\n";
    std::cout << "  candidate:  " << options.candidate
              << (is_oracle ? " (self-test; the graded adapter is --candidate student)"
                            : " (adapter/student_adapter.cpp)")
              << "\n";
    std::cout << "  precision:  " << options.precision << "\n";
    std::cout << "  tolerance:  |got-ref| <= atol + rtol*|ref|; float atol="
              << format_metric(config.tolerance_float.atol) << " rtol=" << format_metric(config.tolerance_float.rtol)
              << ", double atol=" << format_metric(config.tolerance_double.atol)
              << " rtol=" << format_metric(config.tolerance_double.rtol) << "\n";
    std::cout << "  variants:   " << join(variant_names, ", ") << "\n";
    std::cout << "  cases:      " << config.correctness_cases.size() << " per precision\n";
    std::cout << "\n";

    std::size_t variant_checks_passed = 0;
    std::size_t variant_checks_failed = 0;
    std::size_t variant_checks_pending = 0;
    std::size_t cases_passed = 0;
    std::size_t cases_failed = 0;
    std::size_t cases_pending = 0;
    std::size_t cases_not_run = 0;

    for (const minigemm_adapter::Variant& variant : variants) {
      for (const bool is_float : {true, false}) {
        if (is_float && !use_float) continue;
        if (!is_float && !use_double) continue;
        const VariantCheck check =
            check_variant(variant, is_float, config.correctness_cases, config.tolerance_for(is_float));
        cases_passed += check.passed;
        cases_failed += check.failed;
        cases_pending += check.pending;
        cases_not_run += check.cases_planned > check.cases.size() ? check.cases_planned - check.cases.size() : 0;
        const std::string label = std::string(variant.name) + "/" + (is_float ? "float" : "double");
        const std::size_t cases_run = check.cases.size();

        double worst_error = 0.0;
        double worst_ratio = 0.0;
        for (const CaseResult& result : check.cases) {
          if (result.compare.count == 0 && result.outcome == Outcome::pass) continue;
          if (!(result.compare.worst_error <= worst_error) && !std::isnan(worst_error)) {
            worst_error = result.compare.worst_error;
          }
          if (!(result.compare.worst_ratio <= worst_ratio) && !std::isnan(worst_ratio)) {
            worst_ratio = result.compare.worst_ratio;
          }
        }

        if (check.outcome == Outcome::pass) {
          ++variant_checks_passed;
          std::cout << "[PASS]    " << label << ": " << check.passed << "/" << check.cases_planned
                    << " cases within tolerance (worst |error| " << format_metric(worst_error)
                    << ", worst tolerance ratio " << format_metric(worst_ratio) << ")\n";
          print_failure_details(check, options.verbose);
        } else if (check.outcome == Outcome::pending) {
          ++variant_checks_pending;
          std::cout << "[PENDING] " << label << ": not implemented (" << cases_run << "/"
                    << check.cases_planned << " cases run)\n";
          print_failure_details(check, options.verbose);
        } else {
          ++variant_checks_failed;
          std::cout << "[FAIL]    " << label << ": " << check.passed << "/" << check.cases_planned
                    << " cases within tolerance, " << check.failed << " failed (worst |error| "
                    << format_metric(worst_error) << ", worst tolerance ratio " << format_metric(worst_ratio)
                    << ")\n";
          print_failure_details(check, options.verbose);
        }
      }
    }

    if (!is_oracle) {
      std::vector<std::string> missing;
      std::set<std::string> present(variant_names.begin(), variant_names.end());
      for (const std::string& label : config.acceptance.required_labels) {
        if (present.find(label) == present.end()) missing.push_back(label);
      }
      std::cout << "\nBenchmark acceptance labels: required [" << join(config.acceptance.required_labels, ", ")
                << "]; present [" << join(variant_names, ", ") << "]";
      if (missing.empty()) {
        std::cout << "; all present.\n";
      } else {
        std::cout << "; missing [" << join(missing, ", ") << "].\n";
      }
    }

    std::cout << "\nSummary: " << variant_checks_passed << " passed, " << variant_checks_failed << " failed, "
              << variant_checks_pending << " pending (variant/precision checks)\n";
    std::cout << "         cases: " << cases_passed << " passed, " << cases_failed << " failed, " << cases_pending
              << " pending, " << cases_not_run << " not run\n";

    Outcome verdict = Outcome::pass;
    if (variant_checks_failed > 0) {
      verdict = Outcome::fail;
    } else if (variant_checks_pending > 0) {
      verdict = Outcome::pending;
    }

    if (verdict == Outcome::pass) {
      std::cout << "Verdict: PASS\n";
      return 0;
    }
    if (verdict == Outcome::pending) {
      std::cout << "Verdict: PENDING - implement the adapter in adapter/student_adapter.cpp, then re-run "
                   "(see docs/SCAFFOLD.md)\n";
      return 1;
    }
    std::cout << "Verdict: FAIL - see failures above; tolerance and cases are in " << config_path << "\n";
    return 1;
  } catch (const std::exception& exception) {
    std::cerr << "error: " << exception.what() << "\n";
    return 2;
  }
}
