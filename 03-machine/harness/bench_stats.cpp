#include "bench_stats.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace minigemm::scaffold {
namespace {

double quantile(const std::vector<double>& sorted, double fraction) {
  if (sorted.size() == 1) return sorted.front();
  const double position = fraction * static_cast<double>(sorted.size() - 1);
  const std::size_t lower = static_cast<std::size_t>(std::floor(position));
  const std::size_t upper = lower + 1 < sorted.size() ? lower + 1 : lower;
  const double weight = position - static_cast<double>(lower);
  return sorted[lower] * (1.0 - weight) + sorted[upper] * weight;
}

}  // namespace

Stats compute_stats(std::vector<double> samples) {
  if (samples.empty()) throw std::invalid_argument("compute_stats: at least one sample is required");

  Stats stats;
  stats.count = samples.size();
  std::sort(samples.begin(), samples.end());
  stats.min = samples.front();
  stats.max = samples.back();
  stats.p25 = quantile(samples, 0.25);
  stats.median = quantile(samples, 0.5);
  stats.p75 = quantile(samples, 0.75);

  double sum = 0.0;
  for (const double sample : samples) sum += sample;
  stats.mean = sum / static_cast<double>(stats.count);

  if (stats.count > 1) {
    double squared = 0.0;
    for (const double sample : samples) {
      const double deviation = sample - stats.mean;
      squared += deviation * deviation;
    }
    stats.stddev = std::sqrt(squared / static_cast<double>(stats.count - 1));
  }

  stats.relative_spread = stats.median > 0.0 ? (stats.max - stats.min) / stats.median : 0.0;
  return stats;
}

}  // namespace minigemm::scaffold
