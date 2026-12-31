#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace ex {

struct Summary {
  double min{};
  double median{};
  double max{};
  double spread{};  // (max - min) / median, or 0 when the median is 0
};

struct Measurement {
  std::vector<double> seconds;  // one entry per timed call
  double checksum{};            // sum of what the timed calls returned
};

// event name -> value (empty when perf could not count it)
using Counters = std::map<std::string, std::optional<double>, std::less<>>;

// ---- 1, 2 (define in exercises.cpp) ------------------------------------------
Summary summarize(std::vector<double> samples);
double rate_per_second(std::uint64_t operations, std::chrono::nanoseconds elapsed);

// ---- 3 -----------------------------------------------------------------------
// work() takes no arguments and returns a double.
template <class Clock = std::chrono::steady_clock, class Work>
Measurement measure([[maybe_unused]] Work&& work, [[maybe_unused]] std::size_t warmup,
                    [[maybe_unused]] std::size_t repetitions) {
  // YOUR TASK:
  throw std::logic_error("TODO: measure");
}

// ---- 4, 5 (define in exercises.cpp) ------------------------------------------
Counters parse_perf_csv(std::string_view text);
std::optional<double> instructions_per_cycle(const Counters& counters);

}  // namespace ex
