#pragma once

// Summary statistics for benchmark samples (one sample per timed repetition).

#include <cstddef>
#include <vector>

namespace minigemm::scaffold {

struct Stats {
  std::size_t count = 0;
  double min = 0.0;
  double p25 = 0.0;
  double median = 0.0;
  double p75 = 0.0;
  double max = 0.0;
  double mean = 0.0;
  double stddev = 0.0;         // sample standard deviation (n - 1); 0 for n == 1
  double relative_spread = 0.0;  // (max - min) / median; 0 when median <= 0
};

// Computes quantiles by linear interpolation between order statistics
// (position = fraction * (n - 1)). Throws std::invalid_argument for no samples.
Stats compute_stats(std::vector<double> samples);

}  // namespace minigemm::scaffold
