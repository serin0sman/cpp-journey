#include "exercises.hpp"

#include <sstream>

#include <catch2/catch_test_macros.hpp>

namespace {

void check_vec(const Vec2& v, int x, int y) {
    CHECK(v.x == x);
    CHECK(v.y == y);
}

}  // namespace

TEST_CASE("exercise 1: Vec2 adds, subtracts and negates", "[ex1]") {
    const Vec2 a{1, 2};
    const Vec2 b{10, -20};
    check_vec(a + b, 11, -18);
    check_vec(a - b, -9, 22);
    check_vec(-b, -10, 20);
    check_vec(a, 1, 2);

    Vec2 total{1, 1};
    Vec2& returned = (total += a);
    CHECK(&returned == &total);
    check_vec(total, 2, 3);
    (total += a) += a;
    check_vec(total, 4, 7);
}

TEST_CASE("exercise 2: Vec2 scales from either side", "[ex2]") {
    const Vec2 v{3, -4};
    check_vec(v * 2, 6, -8);
    check_vec(2 * v, 6, -8);
    check_vec(v * 0, 0, 0);
    check_vec(-1 * v, -3, 4);
}

TEST_CASE("exercise 3: Vec2 compares for equality", "[ex3]") {
    CHECK(Vec2{1, 2} == Vec2{1, 2});
    CHECK(Vec2{1, 2} != Vec2{1, 3});
    CHECK(Vec2{1, 2} != Vec2{0, 2});
}

TEST_CASE("exercise 3: Vec2 prints and chains", "[ex3]") {
    std::ostringstream out;
    out << Vec2{3, -4} << ' ' << Vec2{};
    CHECK(out.str() == "(3, -4) (0, 0)");
}

TEST_CASE("exercise 4: Version ordering", "[ex4]") {
    const Version one{1, 0, false};
    const Version one_one{1, 1, false};
    const Version one_nine{1, 9, false};
    const Version two_beta{2, 0, true};
    const Version two{2, 0, false};

    CHECK(one < one_one);
    CHECK(one_one < one_nine);
    CHECK(one_nine < two_beta);
    CHECK(two_beta < two);
    CHECK(two > two_beta);
    CHECK(two > one);
    CHECK(one <= one);
    CHECK(one >= one);
    CHECK_FALSE(two < two_beta);
    CHECK_FALSE(one < one);
    CHECK(Version{1, 9, true} > one_one);

    CHECK(one == Version{1, 0, false});
    CHECK(one != Version{1, 0, true});
    CHECK(one != one_one);
    CHECK(one != two);
    CHECK(((two <=> Version{2, 0, false}) == 0));
}

TEST_CASE("exercise 5: byte size literals", "[ex5]") {
    using namespace bytes::literals;
    CHECK((0_B).count == 0);
    CHECK((7_B).count == 7);
    CHECK((2_KiB).count == 2048);
    CHECK((1.5_KiB).count == 1536);
    CHECK((1.3_KiB).count == 1331);
    CHECK((3_MiB).count == 3'145'728);
    CHECK((8192_MiB).count == 8'589'934'592ULL);
    CHECK(1024_B == 1_KiB);
    CHECK(1024_KiB == 1_MiB);
}
