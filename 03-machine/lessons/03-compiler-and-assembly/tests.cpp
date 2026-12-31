#include <catch2/catch_test_macros.hpp>

#include <numeric>
#include <vector>

#include "exercises.hpp"

using ex::Kind;

TEST_CASE("1: overlaps") {
  std::vector<float> v(10);
  const std::span<const float> all{v};
  CHECK(ex::overlaps(all, all));
  CHECK(ex::overlaps(all.subspan(0, 5), all.subspan(4, 3)));
  CHECK(ex::overlaps(all.subspan(4, 3), all.subspan(0, 5)));
  CHECK(ex::overlaps(all, all.subspan(3, 2)));
  CHECK_FALSE(ex::overlaps(all.subspan(0, 5), all.subspan(5, 5)));
  CHECK_FALSE(ex::overlaps(all.subspan(5, 5), all.subspan(0, 5)));
  CHECK_FALSE(ex::overlaps(all.subspan(3, 0), all));
}

TEST_CASE("1: overlaps with two separate arrays") {
  const std::vector<float> a(4);
  const std::vector<float> b(4);
  CHECK_FALSE(ex::overlaps(a, b));
}

TEST_CASE("2: add on separate arrays") {
  const std::vector<float> a{1, 2, 3};
  const std::vector<float> b{10, 20, 30};
  std::vector<float> out(3);
  ex::add(out, a, b);
  CHECK(out == std::vector<float>{11, 22, 33});
  std::vector<float> direct(3);
  ex::add_disjoint(direct.data(), a.data(), b.data(), 3);
  CHECK(direct == out);
}

TEST_CASE("2: the two inputs may be the same data") {
  const std::vector<float> a{1, 2, 3, 4, 5};
  std::vector<float> out(5);
  ex::add(out, a, a);
  CHECK(out == std::vector<float>{2, 4, 6, 8, 10});
  std::vector<float> direct(5);
  ex::add_disjoint(direct.data(), a.data(), a.data(), 5);
  CHECK(direct == out);
}

TEST_CASE("2: add when the output overlaps an input") {
  std::vector<float> v(40, 1.0F);
  const std::vector<float> one(39, 1.0F);
  const std::span<float> all{v};
  // Output shifted one to the right of the input: nothing may cascade.
  ex::add(all.subspan(1), all.first(39), one);
  CHECK(v.front() == 1.0F);
  for (std::size_t i = 1; i < v.size(); ++i) CHECK(v[i] == 2.0F);

  // Output shifted one to the left, overlapping the second input.
  std::iota(v.begin(), v.end(), 0.0F);
  ex::add(all.first(39), one, all.subspan(1));
  for (std::size_t i = 0; i < 39; ++i) CHECK(v[i] == static_cast<float>(i) + 2.0F);

  // Exactly in place.
  std::vector<float> w{1, 2, 3};
  ex::add(w, w, w);
  CHECK(w == std::vector<float>{2, 4, 6});
}

TEST_CASE("2: add rejects mismatched sizes") {
  std::vector<float> three(3);
  const std::vector<float> two(2);
  CHECK_THROWS_AS(ex::add(three, three, two), std::invalid_argument);
  CHECK_THROWS_AS(ex::add(three, two, two), std::invalid_argument);
}

TEST_CASE("3: lane_sums splits by index modulo the lane count") {
  std::vector<float> v(11);
  std::iota(v.begin(), v.end(), 0.0F);  // 0..10
  CHECK(ex::lane_sums<4>(v) == std::array<float, 4>{12, 15, 18, 10});
  CHECK(ex::lane_sums<1>(v) == std::array<float, 1>{55});
  CHECK(ex::lane_sums<8>(v) == std::array<float, 8>{8, 10, 12, 3, 4, 5, 6, 7});
}

TEST_CASE("3: lane_sums on short input") {
  const std::vector<float> v{5.0F};
  CHECK(ex::lane_sums<4>(v) == std::array<float, 4>{5, 0, 0, 0});
  CHECK(ex::lane_sums<2>(std::span<const float>{}) == std::array<float, 2>{0, 0});
}

TEST_CASE("4: classify scalar and packed arithmetic") {
  CHECK(ex::classify("vaddss xmm0,xmm0,DWORD PTR [rax]") == Kind::scalar);
  CHECK(ex::classify("  e0:\tvmulsd xmm0,xmm0,QWORD PTR [rsi+rax*8]") == Kind::scalar);
  CHECK(ex::classify("mulss  xmm0,xmm1") == Kind::scalar);
  CHECK(ex::classify("vfnmadd213sd xmm1,xmm2,xmm3") == Kind::scalar);
  CHECK(ex::classify("vsubps xmm0,xmm1,xmm2") == Kind::packed128);
  CHECK(ex::classify("  60:\tvaddpd ymm0,ymm0,YMMWORD PTR [rsi+rax*1]") == Kind::packed256);
  CHECK(ex::classify("vdivps ymm0,ymm1,ymm2") == Kind::packed256);
  CHECK(ex::classify("vfmadd231ps zmm1,zmm2,zmm3") == Kind::packed512);
}

TEST_CASE("4: classify broadcasts and everything else") {
  CHECK(ex::classify("vbroadcastsd ymm1,QWORD PTR [rdi]") == Kind::broadcast);
  CHECK(ex::classify("  12:\tvbroadcastss zmm0,DWORD PTR [rax]") == Kind::broadcast);
  CHECK(ex::classify("vxorps xmm0,xmm0,xmm0") == Kind::other);
  CHECK(ex::classify("vmovups zmm0,ZMMWORD PTR [rdx+rax*1]") == Kind::other);
  CHECK(ex::classify("vmovss xmm0,DWORD PTR [rax]") == Kind::other);
  CHECK(ex::classify("vpaddd ymm0,ymm1,ymm2") == Kind::other);
  CHECK(ex::classify("add    rax,0x40") == Kind::other);
  CHECK(ex::classify("sub    rcx,rdx") == Kind::other);
  CHECK(ex::classify("  c9:\tret") == Kind::other);
  CHECK(ex::classify("vzeroupper") == Kind::other);
  CHECK(ex::classify("") == Kind::other);
  CHECK(ex::classify("0000000000000100 <sum(float const*, unsigned long)>:") == Kind::other);
}

TEST_CASE("5: instruction_mix over a listing") {
  const ex::Mix m = ex::instruction_mix(
      "0000000000000000 <kernel>:\n"
      "   0:\tvbroadcastsd ymm1,QWORD PTR [rdi]\n"
      "   5:\tvfmadd231ps ymm0,ymm1,ymm2\n"
      "   a:\tvfnmadd213ss xmm3,xmm1,xmm2\n"
      "   f:\tvmulps zmm4,zmm1,zmm2\n"
      "  15:\tvaddss xmm0,xmm0,xmm5\n"
      "  19:\tvxorps xmm2,xmm2,xmm2\n"
      "  1d:\tvmovups ymm3,YMMWORD PTR [rsi]\n"
      "  21:\tadd    rax,0x20\n"
      "  25:\tjne    0 <kernel>\n");
  CHECK(m.scalar == 2);
  CHECK(m.packed == 2);
  CHECK(m.fused == 2);
  CHECK(m.broadcasts == 1);
  CHECK(m.widest_bits == 512);
}

TEST_CASE("5: instruction_mix is not fooled by zeroing") {
  const ex::Mix m = ex::instruction_mix(
      "vxorps xmm0,xmm0,xmm0\nvaddss xmm0,xmm0,xmm1\nvmulss xmm0,xmm0,xmm1");
  CHECK(m.scalar == 2);
  CHECK(m.packed == 0);
  CHECK(m.fused == 0);
  CHECK(m.broadcasts == 0);
  CHECK(m.widest_bits == 0);
}
