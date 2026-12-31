#include <catch2/catch_test_macros.hpp>

#include <numeric>
#include <utility>
#include <vector>

#include "exercises.hpp"

namespace {

// Small integers everywhere, so every sum is exact and == is fair.
template <class T>
std::vector<T> signal(std::size_t n) {
  std::vector<T> v(n);
  for (std::size_t i = 0; i < n; ++i) v[i] = static_cast<T>(static_cast<int>(i * 5 % 7) - 3);
  return v;
}

template <class T>
std::vector<T> weights(std::size_t k) {
  std::vector<T> v(k);
  for (std::size_t t = 0; t < k; ++t) v[t] = static_cast<T>(t % 2 == 0 ? static_cast<int>(t) + 1 : -2);
  return v;
}

// out[j] starts as j % 5; returns what it must hold after one correlation.
template <class T>
std::vector<T> expected(const std::vector<T>& x, const std::vector<T>& taps, std::size_t n) {
  std::vector<T> out(n);
  for (std::size_t j = 0; j < n; ++j) {
    out[j] = static_cast<T>(j % 5);
    for (std::size_t t = 0; t < taps.size(); ++t) out[j] += taps[t] * x[j + t];
  }
  return out;
}

// n outputs with one guard element on each side.
template <class T>
std::vector<T> guarded(std::size_t n) {
  std::vector<T> out(n + 2, static_cast<T>(-999));
  for (std::size_t j = 0; j < n; ++j) out[j + 1] = static_cast<T>(j % 5);
  return out;
}

template <class T>
void check_guarded(const std::vector<T>& got, const std::vector<T>& want) {
  CHECK(got.front() == static_cast<T>(-999));
  CHECK(got.back() == static_cast<T>(-999));
  CHECK(std::vector<T>(got.begin() + 1, got.end() - 1) == want);
}

struct SpyTaps {
  std::vector<float> values;
  mutable std::size_t reads = 0;
  std::size_t size() const { return values.size(); }
  float operator[](std::size_t t) const {
    ++reads;
    return values.at(t);
  }
};

template <class T>
void check_avx2() {
  for (std::size_t n = 0; n <= 40; ++n) {
    for (std::size_t k = 1; k <= 5; ++k) {
      CAPTURE(n, k);
      const std::vector<T> x = signal<T>(n + k - 1);
      const std::vector<T> taps = weights<T>(k);
      std::vector<T> out = guarded<T>(n);
      ex::correlate_avx2(std::span<const T>(x), std::span<const T>(taps),
                         std::span<T>(out).subspan(1, n));
      check_guarded(out, expected(x, taps, n));
    }
  }
}

}  // namespace

TEST_CASE("1: to_tiles lays out the example from the README") {
  std::vector<float> grid(15);
  std::iota(grid.begin(), grid.end(), 0.0F);
  CHECK(ex::tiled_size(3, 5, 2) == 24);
  std::vector<float> tiled(24, -1.0F);
  ex::to_tiles(grid, 3, 5, 2, tiled);
  CHECK(tiled == std::vector<float>{0, 1, 5, 6,   2, 3, 7, 8,   4, 0, 9, 0,
                                    10, 11, 0, 0, 12, 13, 0, 0, 14, 0, 0, 0});
}

TEST_CASE("1: from_tiles undoes to_tiles") {
  for (const auto& [rows, cols] : {std::pair<std::size_t, std::size_t>{1, 1}, {4, 6}, {7, 5},
                                   {5, 9}, {0, 3}}) {
    for (std::size_t tile = 1; tile <= 4; ++tile) {
      CAPTURE(rows, cols, tile);
      std::vector<float> grid(rows * cols);
      std::iota(grid.begin(), grid.end(), 1.0F);
      std::vector<float> tiled(ex::tiled_size(rows, cols, tile), -1.0F);
      ex::to_tiles(grid, rows, cols, tile, tiled);
      std::vector<float> back(rows * cols, -1.0F);
      ex::from_tiles(tiled, rows, cols, tile, back);
      CHECK(back == grid);
    }
  }
}

TEST_CASE("1: tiled functions reject bad arguments") {
  std::vector<float> grid(6);
  std::vector<float> tiled(8);
  std::vector<float> small(6);
  CHECK_THROWS_AS(ex::tiled_size(2, 3, 0), std::invalid_argument);
  CHECK_THROWS_AS(ex::to_tiles(grid, 2, 3, 0, tiled), std::invalid_argument);
  CHECK_THROWS_AS(ex::to_tiles(grid, 2, 3, 2, small), std::invalid_argument);
  CHECK_THROWS_AS(ex::to_tiles(grid, 2, 4, 2, tiled), std::invalid_argument);
  CHECK_THROWS_AS(ex::from_tiles(small, 2, 3, 2, grid), std::invalid_argument);
}

TEST_CASE("2: correlate adds the right values") {
  for (std::size_t n = 0; n <= 13; ++n) {
    for (std::size_t k = 1; k <= 4; ++k) {
      CAPTURE(n, k);
      const std::vector<float> x = signal<float>(n + k - 1);
      const std::vector<float> taps = weights<float>(k);
      std::vector<float> out = guarded<float>(n);
      ex::correlate(x, taps, std::span<float>(out).subspan(1, n));
      check_guarded(out, expected(x, taps, n));
    }
  }
}

TEST_CASE("2: correlate reads each tap once per group of four") {
  for (const auto& [n, k] : {std::pair<std::size_t, std::size_t>{10, 3}, {8, 5}, {3, 2}}) {
    CAPTURE(n, k);
    const std::vector<float> x = signal<float>(n + k - 1);
    const SpyTaps taps{weights<float>(k)};
    std::vector<float> out(n);
    ex::correlate(x, taps, out);
    CHECK(taps.reads == k * (n / 4 + n % 4));
  }
}

TEST_CASE("2: correlate rejects mismatched sizes") {
  const std::vector<float> x(5);
  std::vector<float> out(3);
  CHECK_THROWS_AS(ex::correlate(x, std::vector<float>(2), out), std::invalid_argument);
  CHECK_THROWS_AS(ex::correlate(x, std::vector<float>{}, out), std::invalid_argument);
}

TEST_CASE("3: correlate_chunked feeds the kernel in pieces") {
  const std::size_t n = 6;
  const std::size_t k = 7;
  const std::vector<float> x = signal<float>(n + k - 1);
  const std::vector<float> taps = weights<float>(k);
  for (const std::size_t chunk : {1U, 3U, 7U, 50U}) {
    CAPTURE(chunk);
    std::vector<std::size_t> pieces;
    std::size_t next = 0;  // first tap of the piece about to arrive
    auto kernel = [&](std::span<const float> x_part, std::span<const float> taps_part,
                      std::span<float> out) {
      pieces.push_back(taps_part.size());
      REQUIRE(taps_part.data() == taps.data() + next);
      REQUIRE(x_part.data() == x.data() + next);
      REQUIRE(x_part.size() == out.size() + taps_part.size() - 1);
      for (std::size_t j = 0; j < out.size(); ++j)
        for (std::size_t t = 0; t < taps_part.size(); ++t) out[j] += taps_part[t] * x_part[j + t];
      next += taps_part.size();
    };
    std::vector<float> out = guarded<float>(n);
    ex::correlate_chunked(x, taps, std::span<float>(out).subspan(1, n), chunk, kernel);
    check_guarded(out, expected(x, taps, n));
    CHECK(next == k);
    for (const std::size_t piece : pieces) CHECK(piece <= chunk);
    CHECK(pieces.size() == (k + chunk - 1) / chunk);
  }
  std::vector<float> out(n);
  auto unused = [](std::span<const float>, std::span<const float>, std::span<float>) {};
  CHECK_THROWS_AS(ex::correlate_chunked(x, taps, out, 0, unused), std::invalid_argument);
}

TEST_CASE("4: correlate_avx2 with float") {
  if (__builtin_cpu_supports("avx2") == 0 || __builtin_cpu_supports("fma") == 0) SKIP("no AVX2+FMA");
  check_avx2<float>();
}

TEST_CASE("4: correlate_avx2 with double") {
  if (__builtin_cpu_supports("avx2") == 0 || __builtin_cpu_supports("fma") == 0) SKIP("no AVX2+FMA");
  check_avx2<double>();
}
