#include <catch2/catch_test_macros.hpp>

#include <limits>
#include <vector>

#include "exercises.hpp"

using ex::Isa;

namespace {
bool host_avx2() { return __builtin_cpu_supports("avx2") != 0 && __builtin_cpu_supports("fma") != 0; }
bool host_avx512() { return __builtin_cpu_supports("avx512f") != 0; }

using Kernel = void (*)(std::span<const float>, float, float, std::span<float>);

// Runs the kernel for every length up to 50 on deliberately misaligned data.
void check_affine(Kernel kernel) {
  for (std::size_t n = 0; n <= 50; ++n) {
    CAPTURE(n);
    std::vector<float> x(n + 1);  // input ends exactly where the vector ends
    for (std::size_t i = 0; i < x.size(); ++i) x[i] = static_cast<float>(i) - 20.0F;
    std::vector<float> out(n + 3, -999.0F);  // guard elements on both sides
    kernel(std::span<const float>(x).subspan(1), 0.5F, 3.0F, std::span<float>(out).subspan(1, n));
    CHECK(out.front() == -999.0F);
    for (std::size_t i = 0; i < n; ++i) CHECK(out[i + 1] == 0.5F * x[i + 1] + 3.0F);
    CHECK(out[n + 1] == -999.0F);
    CHECK(out[n + 2] == -999.0F);

    std::vector<float> exact(n);  // output ends exactly where the vector ends
    kernel(std::span<const float>(x).subspan(1), 2.0F, 0.0F, exact);
    for (std::size_t i = 0; i < n; ++i) CHECK(exact[i] == 2.0F * x[i + 1]);
  }
}

std::size_t reference_count(std::span<const float> x, float limit) {
  std::size_t c = 0;
  for (const float v : x) c += v > limit ? 1U : 0U;
  return c;
}

std::vector<float> sample(std::size_t n) {
  std::vector<float> x(n);
  for (std::size_t i = 0; i < n; ++i) x[i] = static_cast<float>((i * 37) % 23) - 11.0F;
  if (n > 3) x[3] = std::numeric_limits<float>::quiet_NaN();
  if (n > 9) x[9] = std::numeric_limits<float>::infinity();
  return x;
}
}  // namespace

TEST_CASE("1: tail_mask") {
  CHECK(ex::tail_mask(0) == 0x0000);
  CHECK(ex::tail_mask(1) == 0x0001);
  CHECK(ex::tail_mask(5) == 0x001F);
  CHECK(ex::tail_mask(15) == 0x7FFF);
  CHECK(ex::tail_mask(16) == 0xFFFF);
  CHECK(ex::tail_mask(1000) == 0xFFFF);
}

TEST_CASE("2: cpu_supports matches the CPU") {
  CHECK(ex::cpu_supports(Isa::scalar));
  CHECK(ex::cpu_supports(Isa::avx2) == host_avx2());
  CHECK(ex::cpu_supports(Isa::avx512) == host_avx512());
}

TEST_CASE("2: best_isa picks the widest") {
  const Isa expected = host_avx512() ? Isa::avx512 : host_avx2() ? Isa::avx2 : Isa::scalar;
  CHECK(ex::best_isa() == expected);
}

TEST_CASE("3: affine_scalar") { check_affine(&ex::affine_scalar); }

TEST_CASE("3: affine_avx2") {
  if (!host_avx2()) SKIP("this CPU has no AVX2+FMA");
  check_affine(&ex::affine_avx2);
}

TEST_CASE("3: affine_avx512") {
  if (!host_avx512()) SKIP("this CPU has no AVX-512");
  check_affine(&ex::affine_avx512);
}

TEST_CASE("3: affine dispatches and validates") {
  const std::vector<float> x{1, 2, 3};
  std::vector<float> out(3);
  ex::affine(Isa::scalar, x, 2.0F, 1.0F, out);
  CHECK(out == std::vector<float>{3, 5, 7});
  if (host_avx2()) {
    ex::affine(Isa::avx2, x, 3.0F, 0.0F, out);
    CHECK(out == std::vector<float>{3, 6, 9});
  }
  if (host_avx512()) {
    ex::affine(Isa::avx512, x, 4.0F, 0.0F, out);
    CHECK(out == std::vector<float>{4, 8, 12});
  } else {
    CHECK_THROWS_AS(ex::affine(Isa::avx512, x, 1.0F, 0.0F, out), std::invalid_argument);
  }
  std::vector<float> wrong(2);
  CHECK_THROWS_AS(ex::affine(Isa::scalar, x, 1.0F, 0.0F, wrong), std::invalid_argument);
}

TEST_CASE("4: count_above_scalar") {
  for (std::size_t n = 0; n <= 40; ++n) {
    CAPTURE(n);
    const std::vector<float> x = sample(n);
    CHECK(ex::count_above_scalar(x, 0.0F) == reference_count(x, 0.0F));
    CHECK(ex::count_above_scalar(x, -11.0F) == reference_count(x, -11.0F));
  }
}

TEST_CASE("4: count_above_avx2") {
  if (!host_avx2()) SKIP("this CPU has no AVX2+FMA");
  for (std::size_t n = 0; n <= 100; ++n) {
    CAPTURE(n);
    const std::vector<float> x = sample(n + 1);
    const auto tail = std::span<const float>(x).subspan(1);
    CHECK(ex::count_above_avx2(tail, 0.0F) == reference_count(tail, 0.0F));
    CHECK(ex::count_above_avx2(tail, -11.0F) == reference_count(tail, -11.0F));
  }
}

TEST_CASE("4: count_above dispatches") {
  const std::vector<float> x = sample(77);
  const std::size_t expected = reference_count(x, 2.0F);
  CHECK(ex::count_above(Isa::scalar, x, 2.0F) == expected);
  if (host_avx2()) CHECK(ex::count_above(Isa::avx2, x, 2.0F) == expected);
  if (host_avx512()) CHECK(ex::count_above(Isa::avx512, x, 2.0F) == expected);
}
