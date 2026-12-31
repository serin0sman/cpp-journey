#include "exercises.hpp"

namespace ex {

Summary summarize([[maybe_unused]] std::vector<double> samples) {
  // YOUR TASK:
  throw std::logic_error("TODO: summarize");
}

double rate_per_second([[maybe_unused]] std::uint64_t operations,
                       [[maybe_unused]] std::chrono::nanoseconds elapsed) {
  // YOUR TASK:
  throw std::logic_error("TODO: rate_per_second");
}

Counters parse_perf_csv([[maybe_unused]] std::string_view text) {
  // YOUR TASK:
  throw std::logic_error("TODO: parse_perf_csv");
}

std::optional<double> instructions_per_cycle([[maybe_unused]] const Counters& counters) {
  // YOUR TASK:
  throw std::logic_error("TODO: instructions_per_cycle");
}

}  // namespace ex
