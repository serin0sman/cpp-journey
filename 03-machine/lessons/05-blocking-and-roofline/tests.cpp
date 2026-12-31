#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <limits>
#include <set>
#include <tuple>
#include <utility>

#include "exercises.hpp"

using Catch::Approx;
using Pieces = std::vector<std::pair<std::size_t, std::size_t>>;

namespace {
Pieces chunks(std::size_t n, std::size_t chunk) {
  Pieces out;
  ex::for_each_chunk(n, chunk, [&out](std::size_t b, std::size_t e) {
    if (out.size() > 100) throw std::runtime_error("too many chunks");
    out.emplace_back(b, e);
  });
  return out;
}

struct SpySource {
  std::size_t height;
  std::size_t width;
  mutable Pieces reads{};
  std::size_t rows() const { return height; }
  std::size_t cols() const { return width; }
  float operator()(std::size_t r, std::size_t c) const {
    reads.emplace_back(r, c);
    return static_cast<float>(100 * r + c);
  }
};

void check_transpose(std::size_t rows, std::size_t cols, std::size_t tile) {
  CAPTURE(rows, cols, tile);
  const SpySource in{rows, cols};
  ex::Matrix out(cols, rows);
  ex::transpose_tiled(in, out, tile);
  CHECK(in.reads.size() == rows * cols);
  for (std::size_t r = 0; r < rows; ++r)
    for (std::size_t c = 0; c < cols; ++c) CHECK(out(c, r) == static_cast<float>(100 * r + c));
}
}  // namespace

TEST_CASE("1: for_each_chunk covers the range") {
  CHECK(chunks(10, 4) == Pieces{{0, 4}, {4, 8}, {8, 10}});
  CHECK(chunks(8, 4) == Pieces{{0, 4}, {4, 8}});
  CHECK(chunks(3, 100) == Pieces{{0, 3}});
  CHECK(chunks(0, 4).empty());
}

TEST_CASE("1: for_each_chunk edge cases") {
  CHECK_THROWS_AS(chunks(5, 0), std::invalid_argument);
  constexpr std::size_t huge = std::numeric_limits<std::size_t>::max();
  constexpr std::size_t half = huge / 2 + 1;
  CHECK(chunks(huge, half) == Pieces{{0, half}, {half, huge}});
}

TEST_CASE("2: transpose_tiled transposes any shape") {
  check_transpose(1, 1, 1);
  check_transpose(5, 7, 2);
  check_transpose(8, 3, 16);
  check_transpose(6, 6, 3);
  check_transpose(0, 4, 2);
}

TEST_CASE("2: transpose_tiled finishes a tile before leaving it") {
  const SpySource in{10, 9};
  ex::Matrix out(9, 10);
  ex::transpose_tiled(in, out, 4);
  REQUIRE(in.reads.size() == 90);
  std::set<std::pair<std::size_t, std::size_t>> left;
  std::pair<std::size_t, std::size_t> current{0, 0};
  for (const auto& [r, c] : in.reads) {
    const std::pair<std::size_t, std::size_t> tile{r / 4, c / 4};
    if (tile == current) continue;
    left.insert(current);
    current = tile;
    CHECK(left.count(current) == 0);
  }
  CHECK(std::set<std::pair<std::size_t, std::size_t>>(in.reads.begin(), in.reads.end()).size() == 90);
}

TEST_CASE("2: transpose_tiled rejects bad arguments") {
  const ex::Matrix in(2, 3);
  ex::Matrix good(3, 2);
  ex::Matrix bad(2, 3);
  CHECK_THROWS_AS(ex::transpose_tiled(in, good, 0), std::invalid_argument);
  CHECK_THROWS_AS(ex::transpose_tiled(in, bad, 2), std::invalid_argument);
}

TEST_CASE("3: triad_cost") {
  const ex::Cost c = ex::triad_cost(1'000);
  CHECK(c.flops == 2'000);
  CHECK(c.bytes == 24'000);
}

TEST_CASE("3: gemv_cost") {
  const ex::Cost c = ex::gemv_cost(3, 5);
  CHECK(c.flops == 30);
  CHECK(c.bytes == 3 * 5 * 4 + 5 * 4 + 3 * 4 * 2);
  const ex::Cost big = ex::gemv_cost(100'000, 100'000);
  CHECK(big.flops == 20'000'000'000ULL);
  CHECK(big.bytes == 40'000'000'000ULL + 400'000ULL + 800'000ULL);
}

TEST_CASE("4: intensity") {
  CHECK(ex::intensity({2, 24}) == Approx(1.0 / 12.0));
  CHECK(ex::intensity({100, 25}) == Approx(4.0));
  CHECK_THROWS_AS(ex::intensity({5, 0}), std::invalid_argument);
}

TEST_CASE("4: the roofline") {
  const ex::Machine m{100.0, 50.0};
  CHECK(ex::ridge_intensity(m) == Approx(2.0));
  CHECK(ex::attainable_gflops(m, 0.5) == Approx(25.0));
  CHECK(ex::attainable_gflops(m, 4.0) == Approx(100.0));
  CHECK(ex::bound_for(m, 0.5) == ex::Bound::memory);
  CHECK(ex::bound_for(m, 2.0) == ex::Bound::compute);
  CHECK(ex::bound_for(m, 4.0) == ex::Bound::compute);
}

TEST_CASE("5: largest_tile") {
  CHECK(ex::largest_tile(32'768, 4, 2) == 64);
  CHECK(ex::largest_tile(32'767, 4, 2) == 63);
  CHECK(ex::largest_tile(1U << 20U, 4, 2) == 362);
  CHECK(ex::largest_tile(7, 8, 1) == 0);
  CHECK_THROWS_AS(ex::largest_tile(100, 0, 1), std::invalid_argument);
  CHECK_THROWS_AS(ex::largest_tile(100, 4, 0), std::invalid_argument);
}
