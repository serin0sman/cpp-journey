// minigemm_bench - reproducible single-thread benchmark driver and acceptance
// checker for the Level 3 oracle scaffold.
//
// Benchmarks the variants exposed by an adapter (oracle or student) at the
// configured shapes, with warmup, repetitions, median/spread and GFLOP/s, and
// evaluates the acceptance thresholds in harness/thresholds.json.
//
// Modes:
//   * acceptance  - --candidate student, all variants, gate enabled (default):
//                   correctness gate at the acceptance case, timing, threshold
//                   checks, PASS/FAIL/PENDING verdict and exit code.
//   * self-test   - --candidate oracle: times the reference; thresholds are
//                   never applied.
//   * report-only - --variant filter and/or --no-gate: numbers without a
//                   threshold verdict; exit 0 only if every requested
//                   measurement completed.

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <exception>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <optional>
#include <sched.h>
#include <set>
#include <span>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include "adapter.hpp"
#include "aligned_buffer.hpp"
#include "bench_stats.hpp"
#include "checker.hpp"
#include "config.hpp"
#include "gemm_oracle.hpp"
#include "json.hpp"

namespace {

using namespace minigemm::scaffold;

struct Options {
  std::string candidate = "student";
  std::string precision;  // empty -> config benchmark.precision
  std::string config_path;
  std::string json_path;
  std::vector<std::string> variants;
  std::optional<std::vector<Shape>> sizes;
  std::optional<int> warmup;
  std::optional<int> repetitions;
  std::optional<int> core;
  bool no_gate = false;
  bool help = false;
};

struct PrecisionSelection {
  bool use_float = false;
  bool use_double = false;
};

struct PinResult {
  bool requested = false;
  bool pinned = false;
  int requested_core = -1;
  int running_on = -1;
  std::string message;
};

struct GateEntry {
  std::string variant;
  bool is_float = true;
  Outcome outcome = Outcome::pass;
  std::string message;
};

struct BenchRow {
  std::string variant;
  bool is_float = true;
  Shape shape;
  int warmup = 0;
  int repetitions = 0;
  Stats time_ms;
  Stats gflops;
  double checksum = 0.0;
};

struct TimingFailure {
  std::string variant;
  bool is_float = true;
  Shape shape;
  std::string message;
};

struct CheckEntry {
  std::string name;
  Outcome outcome = Outcome::pass;
  std::string detail;
};

void print_usage(std::ostream& out) {
  out << "Usage: minigemm_bench [options]\n"
      << "\n"
      << "Times the GEMM variants exposed by an adapter (single-threaded, one call\n"
      << "per repetition), reports median/spread/GFLOP/s, and evaluates the\n"
      << "acceptance thresholds in harness/thresholds.json.\n"
      << "\n"
      << "Options:\n"
      << "  --candidate oracle|student   Adapter to measure (default: student)\n"
      << "  --precision float|double|both\n"
      << "                               Override benchmark.precision from the config\n"
      << "  --variant NAME               Restrict to a variant (repeatable or comma-separated);\n"
      << "                               implies report-only mode (thresholds not evaluated)\n"
      << "  --sizes LIST                 Override benchmark sizes: comma-separated N or MxNxK\n"
      << "  --warmup N                   Warmup calls per measurement (default: config)\n"
      << "  --reps N                     Timed repetitions per measurement (default: config)\n"
      << "  --core N                     Pin to logical CPU N; -1 disables pinning\n"
      << "                               (default: benchmark.pin_core from the config)\n"
      << "  --no-gate                    Skip the correctness gate (forces report-only mode);\n"
      << "                               use with --variant for perf profiling\n"
      << "  --config PATH                Thresholds file (default: harness/thresholds.json)\n"
      << "  --json PATH                  Write the full report as JSON\n"
      << "  -h, --help                   Show this help\n"
      << "\n"
      << "Modes:\n"
      << "  acceptance   --candidate student with no --variant and no --no-gate: runs the\n"
      << "               correctness gate at benchmark.acceptance_case, times every variant,\n"
      << "               checks the thresholds and exits 0 only on PASS.\n"
      << "  self-test    --candidate oracle: times the reference adapter; thresholds are\n"
      << "               never applied.\n"
      << "  report-only  --variant filter and/or --no-gate: prints numbers without a\n"
      << "               threshold verdict; exits 0 only if all requested rows completed.\n"
      << "\n"
      << "Exit codes: 0 = PASS (or complete self-test/report-only run); 1 = FAIL or\n"
      << "            PENDING (or incomplete report-only run); 2 = usage/config error.\n"
      << "\n"
      << "Examples:\n"
      << "  minigemm_bench --candidate student\n"
      << "  minigemm_bench --candidate student --precision both --json build/bench.json\n"
      << "  minigemm_bench --candidate student --variant simd --no-gate --sizes 512 --reps 5\n"
      << "  minigemm_bench --candidate oracle --precision float --sizes 64,128\n";
}

std::vector<std::string_view> split(std::string_view text, char delimiter) {
  std::vector<std::string_view> parts;
  std::size_t start = 0;
  while (true) {
    const std::size_t position = text.find(delimiter, start);
    if (position == std::string_view::npos) {
      parts.push_back(text.substr(start));
      return parts;
    }
    parts.push_back(text.substr(start, position - start));
    start = position + 1;
  }
}

bool parse_int(std::string_view text, int& value) {
  if (text.empty()) return false;
  std::size_t index = 0;
  bool negative = false;
  if (text[0] == '-') {
    negative = true;
    index = 1;
    if (index == text.size()) return false;
  }
  long long accumulator = 0;
  for (; index < text.size(); ++index) {
    const char ch = text[index];
    if (ch < '0' || ch > '9') return false;
    accumulator = accumulator * 10 + (ch - '0');
    if (accumulator > 2147483648LL) return false;
  }
  const long long signed_value = negative ? -accumulator : accumulator;
  if (signed_value < -2147483648LL || signed_value > 2147483647LL) return false;
  value = static_cast<int>(signed_value);
  return true;
}

bool parse_size_token(std::string_view token, Shape& shape) {
  const std::size_t first = token.find('x');
  if (first == std::string_view::npos) {
    int side = 0;
    if (!parse_int(token, side) || side <= 0) return false;
    shape = Shape{side, side, side};
    return true;
  }
  const std::size_t second = token.find('x', first + 1);
  if (second == std::string_view::npos || token.find('x', second + 1) != std::string_view::npos) return false;
  int m = 0;
  int n = 0;
  int k = 0;
  if (!parse_int(token.substr(0, first), m) || !parse_int(token.substr(first + 1, second - first - 1), n) ||
      !parse_int(token.substr(second + 1), k)) {
    return false;
  }
  if (m <= 0 || n <= 0 || k <= 0) return false;
  shape = Shape{m, n, k};
  return true;
}

bool parse_sizes(std::string_view text, std::vector<Shape>& shapes, std::string& error) {
  if (text.empty()) {
    error = "--sizes requires a non-empty list";
    return false;
  }
  for (const std::string_view token : split(text, ',')) {
    Shape shape;
    if (!parse_size_token(token, shape)) {
      error = "invalid size '" + std::string(token) + "' (use N or MxNxK with positive integers)";
      return false;
    }
    shapes.push_back(shape);
  }
  return true;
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
    std::string_view value;
    if (argument == "-h" || argument == "--help") {
      options.help = true;
    } else if (argument == "--no-gate") {
      options.no_gate = true;
    } else if (argument == "--candidate" || argument.rfind("--candidate=", 0) == 0) {
      if (!read_value(argument, "--candidate", index, argc, argv, value)) {
        error = "--candidate requires a value (oracle or student)";
        return false;
      }
      options.candidate = std::string(value);
    } else if (argument == "--precision" || argument.rfind("--precision=", 0) == 0) {
      if (!read_value(argument, "--precision", index, argc, argv, value)) {
        error = "--precision requires a value (float, double or both)";
        return false;
      }
      options.precision = std::string(value);
    } else if (argument == "--config" || argument.rfind("--config=", 0) == 0) {
      if (!read_value(argument, "--config", index, argc, argv, value)) {
        error = "--config requires a path";
        return false;
      }
      options.config_path = std::string(value);
    } else if (argument == "--json" || argument.rfind("--json=", 0) == 0) {
      if (!read_value(argument, "--json", index, argc, argv, value)) {
        error = "--json requires a path";
        return false;
      }
      options.json_path = std::string(value);
    } else if (argument == "--variant" || argument.rfind("--variant=", 0) == 0) {
      if (!read_value(argument, "--variant", index, argc, argv, value)) {
        error = "--variant requires a label";
        return false;
      }
      for (const std::string_view token : split(value, ',')) {
        if (token.empty()) {
          error = "--variant contains an empty label";
          return false;
        }
        options.variants.emplace_back(token);
      }
    } else if (argument == "--sizes" || argument.rfind("--sizes=", 0) == 0) {
      if (!read_value(argument, "--sizes", index, argc, argv, value)) {
        error = "--sizes requires a list";
        return false;
      }
      std::vector<Shape> sizes;
      if (!parse_sizes(value, sizes, error)) return false;
      options.sizes = std::move(sizes);
    } else if (argument == "--warmup" || argument.rfind("--warmup=", 0) == 0) {
      if (!read_value(argument, "--warmup", index, argc, argv, value)) {
        error = "--warmup requires a non-negative integer";
        return false;
      }
      int warmup = 0;
      if (!parse_int(value, warmup) || warmup < 0) {
        error = "--warmup requires a non-negative integer (got '" + std::string(value) + "')";
        return false;
      }
      options.warmup = warmup;
    } else if (argument == "--reps" || argument.rfind("--reps=", 0) == 0) {
      if (!read_value(argument, "--reps", index, argc, argv, value)) {
        error = "--reps requires a positive integer";
        return false;
      }
      int repetitions = 0;
      if (!parse_int(value, repetitions) || repetitions < 1) {
        error = "--reps requires a positive integer (got '" + std::string(value) + "')";
        return false;
      }
      options.repetitions = repetitions;
    } else if (argument == "--core" || argument.rfind("--core=", 0) == 0) {
      if (!read_value(argument, "--core", index, argc, argv, value)) {
        error = "--core requires a CPU number (or -1 to disable pinning)";
        return false;
      }
      int core = 0;
      if (!parse_int(value, core) || core < -1) {
        error = "--core requires a CPU number >= 0, or -1 to disable pinning (got '" + std::string(value) + "')";
        return false;
      }
      options.core = core;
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
  if (!options.precision.empty() && options.precision != "float" && options.precision != "double" &&
      options.precision != "both") {
    error = "--precision must be 'float', 'double' or 'both' (got '" + options.precision + "')";
    return false;
  }
  return true;
}

bool parse_precision(const std::string& text, PrecisionSelection& selection) {
  if (text == "float") {
    selection = PrecisionSelection{true, false};
    return true;
  }
  if (text == "double") {
    selection = PrecisionSelection{false, true};
    return true;
  }
  if (text == "both") {
    selection = PrecisionSelection{true, true};
    return true;
  }
  return false;
}

std::string precision_name(bool is_float) { return is_float ? "float" : "double"; }

std::string precision_label(const PrecisionSelection& selection) {
  if (selection.use_float && selection.use_double) return "both";
  return selection.use_float ? "float" : "double";
}

std::string outcome_upper(Outcome outcome) {
  switch (outcome) {
    case Outcome::pass: return "PASS";
    case Outcome::fail: return "FAIL";
    case Outcome::pending: return "PENDING";
  }
  return "UNKNOWN";
}

std::string format_fixed(double value, int decimals) {
  char buffer[64];
  std::snprintf(buffer, sizeof(buffer), "%.*f", decimals, value);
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

bool shape_equal(const Shape& left, const Shape& right) {
  return left.m == right.m && left.n == right.n && left.k == right.k;
}

double now_seconds() {
  using Clock = std::chrono::steady_clock;
  return std::chrono::duration<double>(Clock::now().time_since_epoch()).count();
}

PinResult pin_to_core(int core) {
  PinResult result;
  result.running_on = sched_getcpu();
  if (core < 0) {
    result.message = "not pinned";
    return result;
  }
  result.requested = true;
  result.requested_core = core;
  if (core >= CPU_SETSIZE) {
    result.message = "requested cpu " + std::to_string(core) + " is outside CPU_SETSIZE; continuing unpinned";
    return result;
  }
  cpu_set_t set;
  CPU_ZERO(&set);
  CPU_SET(core, &set);
  if (sched_setaffinity(0, sizeof(set), &set) == 0) {
    result.pinned = true;
    result.running_on = sched_getcpu();
    result.message = "pinned";
    return result;
  }
  const int saved_errno = errno;
  result.message = "could not pin to cpu " + std::to_string(core) + " (" + std::strerror(saved_errno) +
                   "); continuing unpinned";
  return result;
}

template <typename T>
void call_gemm(const minigemm_adapter::Variant& variant, int m, int n, int k, const T* a, const T* b, T* c) {
  if constexpr (std::is_same_v<T, float>) {
    variant.gemm_float(m, n, k, a, b, c);
  } else {
    variant.gemm_double(m, n, k, a, b, c);
  }
}

struct TimingOutcome {
  bool ok = false;
  bool pending = false;
  std::string message;
  double checksum = 0.0;
  std::vector<double> times_ms;
  std::vector<double> gflops;
};

template <typename T>
TimingOutcome time_variant(const minigemm_adapter::Variant& variant, const Shape& shape, int warmup,
                           int repetitions) {
  TimingOutcome outcome;
  try {
    const std::size_t a_count = element_count(shape.m, shape.k);
    const std::size_t b_count = element_count(shape.k, shape.n);
    const std::size_t c_count = element_count(shape.m, shape.n);
    AlignedBuffer<T> a(a_count);
    AlignedBuffer<T> b(b_count);
    AlignedBuffer<T> c(c_count);
    minigemm::oracle::fill_deterministic(a.data(), a_count, minigemm::oracle::kSeedA);
    minigemm::oracle::fill_deterministic(b.data(), b_count, minigemm::oracle::kSeedB);

    for (int index = 0; index < warmup; ++index) {
      call_gemm<T>(variant, shape.m, shape.n, shape.k, a.data(), b.data(), c.data());
    }
    std::vector<double> seconds;
    seconds.reserve(static_cast<std::size_t>(repetitions));
    for (int index = 0; index < repetitions; ++index) {
      const double start = now_seconds();
      call_gemm<T>(variant, shape.m, shape.n, shape.k, a.data(), b.data(), c.data());
      const double elapsed = now_seconds() - start;
      seconds.push_back(elapsed);
    }
    for (std::size_t index = 0; index < c_count; ++index) {
      outcome.checksum += static_cast<double>(c.data()[index]);
    }
    const double flops =
        2.0 * static_cast<double>(shape.m) * static_cast<double>(shape.n) * static_cast<double>(shape.k);
    outcome.times_ms.reserve(seconds.size());
    outcome.gflops.reserve(seconds.size());
    for (const double elapsed : seconds) {
      const double safe_elapsed = elapsed > 0.0 ? elapsed : 1e-12;
      outcome.times_ms.push_back(elapsed * 1e3);
      outcome.gflops.push_back(flops / safe_elapsed / 1e9);
    }
    outcome.ok = true;
  } catch (const minigemm_adapter::not_implemented& error) {
    outcome.message = std::string("adapter threw not_implemented: ") + error.what();
    outcome.pending = true;
  } catch (const std::exception& error) {
    outcome.message = std::string("exception while timing: ") + error.what();
  } catch (...) {
    outcome.message = "unknown exception while timing";
  }
  return outcome;
}

const GateEntry* find_gate(const std::vector<GateEntry>& gates, const std::string& variant, bool is_float) {
  for (const GateEntry& gate : gates) {
    if (gate.variant == variant && gate.is_float == is_float) return &gate;
  }
  return nullptr;
}

const BenchRow* find_row(const std::vector<BenchRow>& rows, const std::string& variant, bool is_float,
                         const Shape& shape) {
  for (const BenchRow& row : rows) {
    if (row.variant == variant && row.is_float == is_float && shape_equal(row.shape, shape)) return &row;
  }
  return nullptr;
}

JsonValue shape_json(const Shape& shape) {
  JsonValue value = JsonValue::from_object();
  value.object["m"] = JsonValue::from_number(static_cast<double>(shape.m));
  value.object["n"] = JsonValue::from_number(static_cast<double>(shape.n));
  value.object["k"] = JsonValue::from_number(static_cast<double>(shape.k));
  return value;
}

int run(const Options& options) {
  const std::string config_path =
      options.config_path.empty() ? std::string(default_config_path()) : options.config_path;
  if (config_path.empty()) {
    std::cerr << "error: no default config path compiled in; pass --config PATH\n";
    return 2;
  }
  const Config config = load_config(config_path);
  const bool is_oracle = options.candidate == "oracle";

  PrecisionSelection precisions;
  {
    const std::string text = options.precision.empty() ? config.benchmark.precision : options.precision;
    if (!parse_precision(text, precisions)) {
      std::cerr << "error: invalid precision '" << text << "'\n";
      return 2;
    }
  }
  const int warmup = options.warmup.value_or(config.benchmark.warmup);
  const int repetitions = options.repetitions.value_or(config.benchmark.repetitions);
  if (warmup < 0 || repetitions < 1) {
    std::cerr << "error: warmup must be >= 0 and repetitions >= 1\n";
    return 2;
  }
  std::vector<Shape> sizes = options.sizes.value_or(config.benchmark.sizes);

  const std::span<const minigemm_adapter::Variant> all_variants =
      is_oracle ? minigemm_adapter::oracle_variants() : minigemm_adapter::student_variants();
  std::string table_error;
  if (!validate_variants(all_variants, table_error)) {
    std::cerr << "error: " << options.candidate << " adapter: " << table_error << " (see adapter/adapter.hpp)\n";
    return 1;
  }

  std::vector<std::string> all_names;
  std::set<std::string> all_name_set;
  for (const minigemm_adapter::Variant& variant : all_variants) {
    all_names.emplace_back(variant.name);
    all_name_set.insert(std::string(variant.name));
  }
  std::vector<std::size_t> selected;
  if (options.variants.empty()) {
    for (std::size_t index = 0; index < all_variants.size(); ++index) selected.push_back(index);
  } else {
    for (const std::string& requested : options.variants) {
      if (all_name_set.find(requested) == all_name_set.end()) {
        std::cerr << "error: --variant '" << requested << "' is not exposed by the " << options.candidate
                  << " adapter (available: " << join(all_names, ", ") << ")\n";
        return 2;
      }
    }
    const std::set<std::string> requested_set(options.variants.begin(), options.variants.end());
    for (std::size_t index = 0; index < all_variants.size(); ++index) {
      if (requested_set.find(all_names[index]) != requested_set.end()) selected.push_back(index);
    }
  }
  std::vector<std::string> selected_names;
  for (const std::size_t index : selected) selected_names.push_back(all_names[index]);

  const bool filter_active = !options.variants.empty();
  const bool gate_enabled = !is_oracle && !options.no_gate;
  const bool acceptance_mode = !is_oracle && !filter_active && !options.no_gate;
  if (acceptance_mode) {
    const Shape acceptance = config.benchmark.acceptance_case;
    const bool present = std::any_of(sizes.begin(), sizes.end(), [&acceptance](const Shape& shape) {
      return shape_equal(shape, acceptance);
    });
    if (!present) sizes.push_back(acceptance);
  }

  const std::vector<std::string>& required = config.acceptance.required_labels;
  std::vector<std::string> missing_required;
  if (acceptance_mode) {
    for (const std::string& label : required) {
      if (all_name_set.find(label) == all_name_set.end()) missing_required.push_back(label);
    }
  }

  int requested_core = -1;
  if (options.core.has_value()) {
    requested_core = *options.core;
  } else if (config.benchmark.pin_core.has_value()) {
    requested_core = *config.benchmark.pin_core;
  }
  const PinResult pin = pin_to_core(requested_core);

  const std::string mode = is_oracle ? "self-test" : (acceptance_mode ? "acceptance" : "report-only");
  std::cout << "minigemm benchmark harness - Level 3 scaffold\n";
  std::cout << "  build:        " << build_type_string() << "\n";
  std::cout << "  config:       " << config_path << "\n";
  std::cout << "  mode:         " << mode << "\n";
  std::cout << "  candidate:    " << options.candidate
            << (is_oracle ? " (reference adapter; thresholds not applied)" : " (adapter/student_adapter.cpp)")
            << "\n";
  std::cout << "  precision(s): " << precision_label(precisions) << "\n";
  std::cout << "  variants:     " << join(selected_names, ", ") << "\n";
  {
    std::vector<std::string> size_names;
    for (const Shape& shape : sizes) size_names.push_back(shape_string(shape));
    std::cout << "  sizes:        " << join(size_names, ", ") << "\n";
  }
  std::cout << "  warmup:       " << warmup << " call(s); repetitions: " << repetitions << "\n";
  std::cout << "  pin:          ";
  if (pin.pinned) {
    std::cout << "pinned to cpu " << pin.requested_core << " (running on cpu " << pin.running_on << ")\n";
  } else if (pin.requested) {
    std::cout << pin.message << " (running on cpu " << pin.running_on << ")\n";
  } else {
    std::cout << "not pinned (pass --core N or set benchmark.pin_core); running on cpu " << pin.running_on << "\n";
  }
  std::cout << "  peak:         float " << format_fixed(config.acceptance.peak_float_gflops, 1) << " GFLOP/s, double "
            << format_fixed(config.acceptance.peak_double_gflops, 1) << " GFLOP/s (acceptance only)\n";
  if (acceptance_mode) {
    std::cout << "  required:     [" << join(required, ", ") << "]";
    if (missing_required.empty()) {
      std::cout << " (all exposed)\n";
    } else {
      std::cout << " (missing: [" << join(missing_required, ", ") << "])\n";
    }
  }
  if (std::string(build_type_string()) != "Release" && std::string(build_type_string()) != "RelWithDebInfo") {
    std::cout << "  note:         this is a " << build_type_string()
              << " build; benchmark numbers and acceptance floors are only meaningful in Release "
                 "(use --preset release)\n";
  }
  std::cout << "\n";

  // ---- correctness gate ----------------------------------------------------
  std::vector<GateEntry> gates;
  std::cout << "Correctness gate at " << shape_string(config.benchmark.acceptance_case) << ":\n";
  if (!gate_enabled) {
    if (is_oracle) {
      std::cout << "  skipped (oracle is the reference)\n";
    } else {
      std::cout << "  disabled by --no-gate\n";
    }
  } else {
    const Shape gate_shape = config.benchmark.acceptance_case;
    const std::span<const Shape> gate_shapes(&gate_shape, 1);
    for (const std::size_t index : selected) {
      const minigemm_adapter::Variant& variant = all_variants[index];
      for (const bool is_float : {true, false}) {
        if (is_float && !precisions.use_float) continue;
        if (!is_float && !precisions.use_double) continue;
        const VariantCheck check = check_variant(variant, is_float, gate_shapes, config.tolerance_for(is_float));
        GateEntry entry;
        entry.variant = std::string(variant.name);
        entry.is_float = is_float;
        entry.outcome = check.outcome;
        if (check.outcome == Outcome::pass) {
          entry.message = "within tolerance";
        } else {
          entry.message = summarize_check(check, 2);
        }
        gates.push_back(entry);
        std::cout << "  [" << outcome_upper(entry.outcome) << "] " << entry.variant << "/"
                  << precision_name(is_float) << ": " << entry.message << "\n";
      }
    }
    std::size_t gate_pass = 0;
    std::size_t gate_fail = 0;
    std::size_t gate_pending = 0;
    for (const GateEntry& gate : gates) {
      if (gate.outcome == Outcome::pass) ++gate_pass;
      else if (gate.outcome == Outcome::fail) ++gate_fail;
      else ++gate_pending;
    }
    std::cout << "  gate: " << gate_pass << " passed, " << gate_fail << " failed, " << gate_pending << " pending\n";
  }
  std::cout << "\n";

  // ---- timing --------------------------------------------------------------
  std::vector<BenchRow> rows;
  std::vector<TimingFailure> timing_failures;
  for (const std::size_t index : selected) {
    const minigemm_adapter::Variant& variant = all_variants[index];
    const std::string name(variant.name);
    for (const bool is_float : {true, false}) {
      if (is_float && !precisions.use_float) continue;
      if (!is_float && !precisions.use_double) continue;
      if (gate_enabled) {
        const GateEntry* gate = find_gate(gates, name, is_float);
        if (gate != nullptr && gate->outcome != Outcome::pass) continue;
      }
      for (const Shape& shape : sizes) {
        const TimingOutcome timing =
            is_float ? time_variant<float>(variant, shape, warmup, repetitions)
                     : time_variant<double>(variant, shape, warmup, repetitions);
        if (!timing.ok) {
          timing_failures.push_back(TimingFailure{name, is_float, shape, timing.message});
          continue;
        }
        BenchRow row;
        row.variant = name;
        row.is_float = is_float;
        row.shape = shape;
        row.warmup = warmup;
        row.repetitions = repetitions;
        row.time_ms = compute_stats(timing.times_ms);
        row.gflops = compute_stats(timing.gflops);
        row.checksum = timing.checksum;
        rows.push_back(std::move(row));
      }
    }
  }

  std::cout << "Benchmark results (single-threaded call wall time; spread = (max-min)/median):\n";
  if (rows.empty()) {
    std::cout << "  (no rows produced)\n";
  } else {
    std::cout << "  " << std::left << std::setw(7) << "prec" << std::setw(11) << "variant" << std::setw(15)
              << "shape" << std::right << std::setw(11) << "median ms" << std::setw(13) << "GFLOP/s"
              << std::setw(10) << "min" << std::setw(10) << "max" << std::setw(9) << "spread" << std::setw(9)
              << "% peak" << "\n";
    for (const BenchRow& row : rows) {
      const double peak = config.peak_gflops_for(row.is_float);
      std::cout << "  " << std::left << std::setw(7) << precision_name(row.is_float) << std::setw(11) << row.variant
                << std::setw(15) << shape_string(row.shape) << std::right << std::setw(11)
                << format_fixed(row.time_ms.median, 3) << std::setw(13) << format_fixed(row.gflops.median, 2)
                << std::setw(10) << format_fixed(row.gflops.min, 2) << std::setw(10)
                << format_fixed(row.gflops.max, 2) << std::setw(9)
                << format_fixed(row.gflops.relative_spread * 100.0, 1) + "%" << std::setw(9)
                << format_fixed(100.0 * row.gflops.median / peak, 1) << "\n";
    }
  }
  if (!timing_failures.empty()) {
    std::cout << "\nTiming failures:\n";
    for (const TimingFailure& failure : timing_failures) {
      std::cout << "  [FAIL] " << failure.variant << "/" << precision_name(failure.is_float) << " "
                << shape_string(failure.shape) << ": " << failure.message << "\n";
    }
  }
  std::cout << "\n";

  // ---- acceptance checks ---------------------------------------------------
  std::vector<CheckEntry> checks;
  bool hard_failure = false;
  bool pending_required = false;
  auto record = [&checks, &hard_failure, &pending_required](std::string name, Outcome outcome, std::string detail) {
    if (outcome == Outcome::fail) hard_failure = true;
    if (outcome == Outcome::pending) pending_required = true;
    checks.push_back(CheckEntry{std::move(name), outcome, std::move(detail)});
  };

  std::string status;
  std::string verdict_message;
  int exit_code = 0;

  if (acceptance_mode) {
    for (const TimingFailure& failure : timing_failures) {
      record("timing " + failure.variant + "/" + precision_name(failure.is_float), Outcome::fail, failure.message);
    }
    for (const std::size_t index : selected) {
      const std::string name = all_names[index];
      if (std::find(required.begin(), required.end(), name) != required.end()) continue;
      for (const bool is_float : {true, false}) {
        if (is_float && !precisions.use_float) continue;
        if (!is_float && !precisions.use_double) continue;
        const GateEntry* gate = find_gate(gates, name, is_float);
        if (gate != nullptr && gate->outcome == Outcome::fail) {
          record("gate " + name + "/" + precision_name(is_float), Outcome::fail, gate->message);
        }
      }
    }
    for (const std::string& label : missing_required) {
      record("required label '" + label + "'", Outcome::pending,
             "not exposed by the adapter; add it to kVariants in adapter/student_adapter.cpp");
    }

    for (const bool is_float : {true, false}) {
      if (is_float && !precisions.use_float) continue;
      if (!is_float && !precisions.use_double) continue;
      const std::string pname = precision_name(is_float);
      const double peak = config.peak_gflops_for(is_float);
      std::map<std::string, const BenchRow*> required_rows;
      bool precision_failure = false;

      for (const std::string& label : required) {
        const GateEntry* gate = find_gate(gates, label, is_float);
        if (gate != nullptr && gate->outcome != Outcome::pass) {
          record(pname + "/" + label + " correctness", gate->outcome, gate->message);
          if (gate->outcome == Outcome::fail) precision_failure = true;
          continue;
        }
        if (std::find(missing_required.begin(), missing_required.end(), label) != missing_required.end()) {
          continue;  // already recorded as a missing required label
        }
        const BenchRow* row = find_row(rows, label, is_float, config.benchmark.acceptance_case);
        if (row == nullptr) {
          const bool timing_failed =
              std::any_of(timing_failures.begin(), timing_failures.end(), [&](const TimingFailure& failure) {
                return failure.variant == label && failure.is_float == is_float;
              });
          precision_failure = true;
          if (!timing_failed) {
            record(pname + "/" + label + " correctness", Outcome::fail, "no measurement available");
          }
          continue;
        }
        required_rows[label] = row;
        const double fraction = config.acceptance.min_fraction_of_peak.at(label);
        const double floor_gflops = fraction * peak;
        const bool passed = row->gflops.median >= floor_gflops;
        const std::string detail = format_fixed(row->gflops.median, 2) + " GFLOP/s " + (passed ? ">=" : "<") + " " +
                                   format_fixed(floor_gflops, 2) + " GFLOP/s (" +
                                   format_fixed(fraction * 100.0, 2) + "% of " + format_fixed(peak, 2) +
                                   " GFLOP/s peak)";
        record(pname + "/" + label + " floor", passed ? Outcome::pass : Outcome::fail, detail);
      }

      if (required_rows.size() != required.size()) {
        if (!precision_failure) {
          record(pname + "/best speedup over naive", Outcome::pending,
                 "waiting for all required labels to be measured");
          if (config.acceptance.max_relative_spread.has_value()) {
            record(pname + "/best spread", Outcome::pending, "waiting for all required labels to be measured");
          }
        }
        continue;
      }

      const BenchRow* naive = required_rows.at("naive");
      const BenchRow* best = nullptr;
      for (const auto& [label, row] : required_rows) {
        (void)label;
        if (best == nullptr || row->gflops.median > best->gflops.median) best = row;
      }
      const double speedup =
          naive->gflops.median > 0.0 ? best->gflops.median / naive->gflops.median : 0.0;
      const bool speedup_passed = speedup >= config.acceptance.min_speedup_over_naive;
      record(pname + "/best speedup over naive", speedup_passed ? Outcome::pass : Outcome::fail,
             format_fixed(speedup, 2) + "x (best '" + best->variant + "' " + format_fixed(best->gflops.median, 2) +
                 " GFLOP/s / naive " + format_fixed(naive->gflops.median, 2) + " GFLOP/s) " +
                 (speedup_passed ? ">=" : "<") + " " + format_fixed(config.acceptance.min_speedup_over_naive, 2) +
                 "x");
      if (config.acceptance.max_relative_spread.has_value()) {
        const double limit = *config.acceptance.max_relative_spread;
        const bool spread_passed = best->gflops.relative_spread <= limit;
        record(pname + "/best spread", spread_passed ? Outcome::pass : Outcome::fail,
               format_fixed(best->gflops.relative_spread * 100.0, 1) + "% (max-min)/median of best '" +
                   best->variant + "' " + (spread_passed ? "<=" : ">") + " " + format_fixed(limit * 100.0, 1) +
                   "%");
      }
    }

    std::cout << "Acceptance checks (case " << shape_string(config.benchmark.acceptance_case) << ", single-threaded):\n";
    if (checks.empty()) {
      std::cout << "  (no checks; nothing measured)\n";
    } else {
      for (const CheckEntry& check : checks) {
        std::cout << "  [" << outcome_upper(check.outcome) << "] " << check.name << ": " << check.detail << "\n";
      }
    }
    std::cout << "\n";

    if (hard_failure) {
      status = "FAIL";
      verdict_message = "acceptance thresholds or gates failed; see checks above";
      exit_code = 1;
      std::cout << "Verdict: FAIL - " << verdict_message << "\n";
    } else if (pending_required) {
      status = "PENDING";
      verdict_message = "implement the missing stages in adapter/student_adapter.cpp (labels naive, blocked, simd)";
      exit_code = 1;
      std::cout << "Verdict: PENDING - " << verdict_message << "\n";
    } else {
      status = "PASS";
      verdict_message = "acceptance thresholds met (roofline, assembly and comparison write-up still need review)";
      exit_code = 0;
      std::cout << "Verdict: PASS - " << verdict_message << "\n";
    }
  } else {
    bool complete = timing_failures.empty();
    for (const std::size_t index : selected) {
      const std::string name = all_names[index];
      for (const bool is_float : {true, false}) {
        if (is_float && !precisions.use_float) continue;
        if (!is_float && !precisions.use_double) continue;
        if (gate_enabled) {
          const GateEntry* gate = find_gate(gates, name, is_float);
          if (gate != nullptr && gate->outcome != Outcome::pass) complete = false;
        }
        for (const Shape& shape : sizes) {
          if (find_row(rows, name, is_float, shape) == nullptr) complete = false;
        }
      }
    }
    if (is_oracle) {
      status = "SELF_TEST";
      verdict_message = "oracle adapter measured; acceptance thresholds were not applied";
    } else {
      status = "REPORT_ONLY";
      verdict_message = "thresholds not evaluated (--variant filter or --no-gate)";
    }
    if (!complete) {
      verdict_message += "; not all requested measurements completed";
      exit_code = 1;
    }
    std::cout << "Verdict: " << status << " - " << verdict_message << "\n";
  }

  // ---- JSON report ---------------------------------------------------------
  if (!options.json_path.empty()) {
    JsonValue report = JsonValue::from_object();
    report.object["schema"] = JsonValue::from_number(1);
    report.object["tool"] = JsonValue::from_string("minigemm_bench");
    report.object["mode"] = JsonValue::from_string(mode);
    report.object["candidate"] = JsonValue::from_string(options.candidate);
    report.object["build_type"] = JsonValue::from_string(build_type_string());

    JsonValue config_json = JsonValue::from_object();
    config_json.object["path"] = JsonValue::from_string(config_path);
    config_json.object["warmup"] = JsonValue::from_number(static_cast<double>(warmup));
    config_json.object["repetitions"] = JsonValue::from_number(static_cast<double>(repetitions));
    config_json.object["precision"] = JsonValue::from_string(precision_label(precisions));
    config_json.object["pin_core"] = pin.requested ? JsonValue::from_number(static_cast<double>(pin.requested_core))
                                                   : JsonValue{};
    config_json.object["pinned"] = JsonValue::from_bool(pin.pinned);
    config_json.object["running_on_cpu"] = JsonValue::from_number(static_cast<double>(pin.running_on));
    JsonValue sizes_json = JsonValue::from_array();
    for (const Shape& shape : sizes) sizes_json.array.push_back(shape_json(shape));
    config_json.object["sizes"] = std::move(sizes_json);
    config_json.object["acceptance_case"] = shape_json(config.benchmark.acceptance_case);
    report.object["config"] = std::move(config_json);

    JsonValue gate_json = JsonValue::from_object();
    gate_json.object["enabled"] = JsonValue::from_bool(gate_enabled);
    gate_json.object["case"] = shape_json(config.benchmark.acceptance_case);
    JsonValue gate_results = JsonValue::from_array();
    for (const GateEntry& gate : gates) {
      JsonValue entry = JsonValue::from_object();
      entry.object["variant"] = JsonValue::from_string(gate.variant);
      entry.object["precision"] = JsonValue::from_string(precision_name(gate.is_float));
      entry.object["outcome"] = JsonValue::from_string(outcome_name(gate.outcome));
      entry.object["message"] = JsonValue::from_string(gate.message);
      gate_results.array.push_back(std::move(entry));
    }
    gate_json.object["results"] = std::move(gate_results);
    report.object["gate"] = std::move(gate_json);

    JsonValue timing_json = JsonValue::from_array();
    for (const TimingFailure& failure : timing_failures) {
      JsonValue entry = JsonValue::from_object();
      entry.object["variant"] = JsonValue::from_string(failure.variant);
      entry.object["precision"] = JsonValue::from_string(precision_name(failure.is_float));
      entry.object["shape"] = shape_json(failure.shape);
      entry.object["message"] = JsonValue::from_string(failure.message);
      timing_json.array.push_back(std::move(entry));
    }
    report.object["timing_failures"] = std::move(timing_json);

    JsonValue results_json = JsonValue::from_array();
    for (const BenchRow& row : rows) {
      JsonValue entry = JsonValue::from_object();
      entry.object["precision"] = JsonValue::from_string(precision_name(row.is_float));
      entry.object["variant"] = JsonValue::from_string(row.variant);
      entry.object["shape"] = shape_json(row.shape);
      entry.object["warmup"] = JsonValue::from_number(static_cast<double>(row.warmup));
      entry.object["repetitions"] = JsonValue::from_number(static_cast<double>(row.repetitions));
      entry.object["median_ms"] = JsonValue::from_number(row.time_ms.median);
      entry.object["min_ms"] = JsonValue::from_number(row.time_ms.min);
      entry.object["max_ms"] = JsonValue::from_number(row.time_ms.max);
      entry.object["median_gflops"] = JsonValue::from_number(row.gflops.median);
      entry.object["min_gflops"] = JsonValue::from_number(row.gflops.min);
      entry.object["max_gflops"] = JsonValue::from_number(row.gflops.max);
      entry.object["p25_gflops"] = JsonValue::from_number(row.gflops.p25);
      entry.object["p75_gflops"] = JsonValue::from_number(row.gflops.p75);
      entry.object["mean_gflops"] = JsonValue::from_number(row.gflops.mean);
      entry.object["stddev_gflops"] = JsonValue::from_number(row.gflops.stddev);
      entry.object["relative_spread"] = JsonValue::from_number(row.gflops.relative_spread);
      entry.object["checksum"] = JsonValue::from_number(row.checksum);
      results_json.array.push_back(std::move(entry));
    }
    report.object["results"] = std::move(results_json);

    JsonValue checks_json = JsonValue::from_array();
    for (const CheckEntry& check : checks) {
      JsonValue entry = JsonValue::from_object();
      entry.object["name"] = JsonValue::from_string(check.name);
      entry.object["outcome"] = JsonValue::from_string(outcome_name(check.outcome));
      entry.object["detail"] = JsonValue::from_string(check.detail);
      checks_json.array.push_back(std::move(entry));
    }
    report.object["checks"] = std::move(checks_json);

    JsonValue verdict_json = JsonValue::from_object();
    verdict_json.object["status"] = JsonValue::from_string(status);
    verdict_json.object["message"] = JsonValue::from_string(verdict_message);
    verdict_json.object["exit_code"] = JsonValue::from_number(static_cast<double>(exit_code));
    report.object["verdict"] = std::move(verdict_json);

    std::ofstream output(options.json_path);
    if (!output) {
      std::cerr << "error: cannot write JSON report to '" << options.json_path << "'\n";
      return 2;
    }
    output << to_json(report) << "\n";
    if (!output) {
      std::cerr << "error: failed while writing JSON report to '" << options.json_path << "'\n";
      return 2;
    }
    std::cout << "Report written to: " << options.json_path << "\n";
  }

  return exit_code;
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
    return run(options);
  } catch (const std::exception& exception) {
    std::cerr << "error: " << exception.what() << "\n";
    return 2;
  }
}
