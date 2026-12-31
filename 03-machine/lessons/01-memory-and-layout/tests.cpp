#include <catch2/catch_test_macros.hpp>

#include <cstdlib>
#include <cstring>
#include <numeric>

#include "exercises.hpp"

// The test replaces the aligned forms of operator new/delete so it can see
// whether your memory is given back.
namespace {
std::size_t g_live = 0;
std::size_t g_freed_alignment = 0;
}  // namespace

void* operator new(std::size_t bytes, std::align_val_t alignment) {
  const auto align = static_cast<std::size_t>(alignment);
  const std::size_t rounded = (bytes / align + 1) * align;
  void* p = std::aligned_alloc(align, rounded);
  if (p == nullptr) throw std::bad_alloc{};
  std::memset(p, 0xAB, rounded);  // so "it happened to be zero" does not count
  ++g_live;
  return p;
}

void operator delete(void* p, std::align_val_t alignment) noexcept {
  if (p == nullptr) return;
  --g_live;
  g_freed_alignment = static_cast<std::size_t>(alignment);
  std::free(p);
}

void operator delete(void* p, std::size_t, std::align_val_t alignment) noexcept {
  ::operator delete(p, alignment);
}

TEST_CASE("1: is_aligned looks at the address") {
  alignas(64) static char buffer[128];
  CHECK(ex::is_aligned(buffer, 64));
  CHECK_FALSE(ex::is_aligned(buffer + 1, 2));
  CHECK(ex::is_aligned(buffer + 8, 8));
  CHECK_FALSE(ex::is_aligned(buffer + 8, 16));
}

TEST_CASE("1: cache_line_of groups neighbouring addresses") {
  alignas(128) static char buffer[256];
  const std::uintptr_t first = ex::cache_line_of(buffer);
  CHECK(ex::cache_line_of(buffer + 63) == first);
  CHECK(ex::cache_line_of(buffer + 64) == first + 1);
  CHECK(ex::cache_line_of(buffer + 128, 128) == ex::cache_line_of(buffer, 128) + 1);
}

TEST_CASE("2: Sample has no wasted padding") {
  CHECK(sizeof(ex::Sample) == 16);
  CHECK(std::is_same_v<decltype(ex::Sample::tag), char>);
  CHECK(std::is_same_v<decltype(ex::Sample::weight), double>);
  CHECK(std::is_same_v<decltype(ex::Sample::flag), char>);
  CHECK(std::is_same_v<decltype(ex::Sample::count), int>);
}

TEST_CASE("2: each Tally has a cache line to itself") {
  CHECK(alignof(ex::Tally) == 64);
  CHECK(sizeof(ex::Tally[4]) == 256);
}

TEST_CASE("3: make_aligned gives aligned, zeroed memory and frees it") {
  const std::size_t before = g_live;
  {
    auto floats = ex::make_aligned<float>(100);
    REQUIRE(floats != nullptr);
    CHECK(reinterpret_cast<std::uintptr_t>(floats.get()) % 64 == 0);
    CHECK(g_live == before + 1);
    for (std::size_t i = 0; i < 100; ++i) CHECK(floats[i] == 0.0F);
    floats[99] = 1.5F;
  }
  CHECK(g_live == before);
}

TEST_CASE("3: the deleter frees with the alignment that was asked for") {
  const std::size_t before = g_live;
  {
    auto wide = ex::make_aligned<double>(3, 256);
    CHECK(reinterpret_cast<std::uintptr_t>(wide.get()) % 256 == 0);
    auto moved = std::move(wide);
    CHECK(wide == nullptr);
    CHECK(g_live == before + 1);
  }
  CHECK(g_live == before);
  CHECK(g_freed_alignment == 256);
}

TEST_CASE("4: GridView indexes row-major through a stride") {
  std::vector<int> cells(3 * 6, 0);
  const ex::GridView grid(cells, 3, 4, 6);
  grid(2, 3) = 7;
  grid(1, 0) = 5;
  CHECK(cells[2 * 6 + 3] == 7);
  CHECK(cells[6] == 5);
}

TEST_CASE("4: GridView rejects bad shapes and indexes") {
  std::vector<int> cells(10);
  CHECK_THROWS_AS(ex::GridView(cells, 2, 4, 3), std::invalid_argument);
  CHECK_THROWS_AS(ex::GridView(cells, 3, 4, 4), std::invalid_argument);
  REQUIRE_NOTHROW(ex::GridView(cells, 2, 4, 6));  // needs exactly 10
  const ex::GridView grid(cells, 2, 4, 6);
  CHECK_THROWS_AS(grid(2, 0), std::out_of_range);
  CHECK_THROWS_AS(grid(0, 4), std::out_of_range);
}

TEST_CASE("4: block() is a view of the same memory, not a copy") {
  std::vector<int> cells(5 * 7);
  std::iota(cells.begin(), cells.end(), 0);
  const ex::GridView grid(cells, 5, 7, 7);
  const ex::GridView tile = grid.block(1, 2, 3, 4);
  CHECK(tile.rows() == 3);
  CHECK(tile.cols() == 4);
  CHECK(tile.stride() == 7);
  CHECK(tile(0, 0) == 9);
  CHECK(tile(2, 3) == 26);
  tile(1, 1) = -1;
  CHECK(cells[2 * 7 + 3] == -1);
  CHECK(tile.block(1, 1, 2, 2)(0, 0) == -1);
  CHECK_THROWS_AS(grid.block(3, 0, 3, 7), std::out_of_range);
  CHECK_THROWS_AS(grid.block(0, 5, 1, 3), std::out_of_range);
}

namespace {
struct SpyGrid {
  std::size_t height;
  std::size_t width;
  mutable std::vector<std::size_t> reads{};
  std::size_t rows() const { return height; }
  std::size_t cols() const { return width; }
  int operator()(std::size_t r, std::size_t c) const {
    reads.push_back(r * width + c);
    return static_cast<int>(10 * r + c);
  }
};
}  // namespace

TEST_CASE("5: column_sums reads memory in order") {
  const SpyGrid spy{3, 4};
  CHECK(ex::column_sums(spy) == std::vector<long>{30, 33, 36, 39});
  std::vector<std::size_t> in_order(12);
  std::iota(in_order.begin(), in_order.end(), std::size_t{0});
  CHECK(spy.reads == in_order);
}

TEST_CASE("5: column_sums handles a grid with no rows") {
  const SpyGrid spy{0, 3};
  CHECK(ex::column_sums(spy) == std::vector<long>{0, 0, 0});
  CHECK(spy.reads.empty());
}
