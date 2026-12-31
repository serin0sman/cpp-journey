#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <ratio>

#include "exercises.hpp"

using Catch::Approx;

TEST_CASE("1: summarize odd and even counts") {
  const ex::Summary odd = ex::summarize({5.0, 1.0, 3.0});
  CHECK(odd.min == 1.0);
  CHECK(odd.median == 3.0);
  CHECK(odd.max == 5.0);
  CHECK(odd.spread == Approx(4.0 / 3.0));
  CHECK(ex::summarize({4.0, 1.0, 3.0, 2.0}).median == 2.5);
}

TEST_CASE("1: summarize edge cases") {
  CHECK_THROWS_AS(ex::summarize({}), std::invalid_argument);
  CHECK(ex::summarize({7.0}).median == 7.0);
  CHECK(ex::summarize({0.0, 0.0, 0.0}).spread == 0.0);
}

TEST_CASE("2: rate_per_second") {
  using std::chrono::nanoseconds;
  CHECK(ex::rate_per_second(1'000, nanoseconds{1'000'000'000}) == Approx(1'000.0));
  CHECK(ex::rate_per_second(3, nanoseconds{2}) == Approx(1.5e9));
  CHECK(ex::rate_per_second(8'000'000'000ULL, nanoseconds{500'000'000}) == Approx(1.6e10));
  CHECK(ex::rate_per_second(10, nanoseconds{0}) == 0.0);
}

namespace {
struct FakeClock {
  using rep = std::int64_t;
  using period = std::nano;
  using duration = std::chrono::duration<rep, period>;
  using time_point = std::chrono::time_point<FakeClock>;
  static constexpr bool is_steady = true;
  static inline std::int64_t ticks = 0;
  static time_point now() { return time_point{duration{ticks}}; }
};
}  // namespace

TEST_CASE("3: measure times only the repetitions") {
  int calls = 0;
  auto work = [&calls] {
    FakeClock::ticks += (calls + 1) * 1'000;  // call i lasts (i+1) microseconds
    return static_cast<double>(calls++);
  };
  const ex::Measurement m = ex::measure<FakeClock>(work, 2, 3);
  CHECK(calls == 5);
  REQUIRE(m.seconds.size() == 3);
  CHECK(m.seconds[0] == Approx(3e-6));
  CHECK(m.seconds[1] == Approx(4e-6));
  CHECK(m.seconds[2] == Approx(5e-6));
  CHECK(m.checksum == 9.0);
}

TEST_CASE("3: measure works with the real clock") {
  int calls = 0;
  const ex::Measurement m = ex::measure([&calls] { ++calls; return 2.0; }, 0, 4);
  CHECK(calls == 4);
  CHECK(m.seconds.size() == 4);
  CHECK(m.checksum == 8.0);
  for (const double s : m.seconds) CHECK(s >= 0.0);
}

TEST_CASE("4: parse_perf_csv reads perf's output") {
  const ex::Counters c = ex::parse_perf_csv(
      "# started on Wed Dec 30 20:59:22 2026\n"
      "\n"
      "0.37,msec,task-clock:u,369710,100.00,,\n"
      "189075,,cycles:u,369710,100.00,,\n"
      "172057,,instructions:u,369710,100.00,0.91,insn per cycle\n"
      "<not supported>,,cache-misses:u,0,100.00,,\n"
      "<not counted>,,branches,0,0.00,,");
  REQUIRE(c.size() == 5);
  CHECK(c.at("task-clock") == 0.37);
  CHECK(c.at("cycles") == 189075.0);
  CHECK(c.at("instructions") == 172057.0);
  CHECK_FALSE(c.at("cache-misses").has_value());
  CHECK_FALSE(c.at("branches").has_value());
}

TEST_CASE("4: parse_perf_csv rejects damaged lines") {
  CHECK_THROWS_AS(ex::parse_perf_csv("123,cycles\n"), std::runtime_error);
  CHECK_THROWS_AS(ex::parse_perf_csv("lots,,cycles,1,100.00,,\n"), std::runtime_error);
  CHECK_THROWS_AS(ex::parse_perf_csv("12abc,,cycles,1,100.00,,\n"), std::runtime_error);
  CHECK(ex::parse_perf_csv("# only a comment\n").empty());
}

TEST_CASE("5: instructions_per_cycle") {
  CHECK(ex::instructions_per_cycle({{"cycles", 200.0}, {"instructions", 500.0}}) == 2.5);
  CHECK_FALSE(ex::instructions_per_cycle({{"cycles", 200.0}}).has_value());
  CHECK_FALSE(ex::instructions_per_cycle({{"cycles", 0.0}, {"instructions", 1.0}}).has_value());
  CHECK_FALSE(
      ex::instructions_per_cycle({{"cycles", std::nullopt}, {"instructions", 1.0}}).has_value());
}
