#include "exercises.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <cstdint>
#include <string>
#include <type_traits>
#include <vector>

namespace {

struct Square {
    double side;
    double area() const { return side * side; }
};
struct Tile {
    int area() const { return 4; }
};
struct Nameless {};
struct Changing {
    [[maybe_unused]] double area() { return 1.0; }  // not callable on a const object
};

template <class A, class B>
concept can_subtract = requires(A a, B b) { a - b; };
template <class A, class B>
concept can_add = requires(A a, B b) { a + b; };
template <class T>
concept can_total = requires(const std::vector<T>& v) { total_area(v); };

// Templates, so something still missing fails the test, not the build.
template <class P, class O>
void check_move_point(P point, O offset, int x, int y) {
    if constexpr (can_add<P, O>) {
        const P moved = point + offset;
        CHECK(moved.x == x);
        CHECK(moved.y == y);
    } else {
        FAIL("point + offset does not compile");
    }
}

template <class T>
void check_total(const std::vector<T>& shapes, double expected) {
    if constexpr (can_total<T>) {
        CHECK_THAT(total_area(shapes), Catch::Matchers::WithinAbs(expected, 1e-9));
    } else {
        FAIL("total_area rejects a type that has area()");
    }
}

}  // namespace

TEST_CASE("count_char works at run time and at compile time", "[ex1]") {
    constexpr std::size_t in_banana = count_char("banana", 'a');
    CHECK(in_banana == 3);
    CHECK(count_char("", 'a') == 0);
    CHECK(count_char(std::string("mississippi"), 's') == 4);
}

TEST_CASE("widened_t picks the wider type", "[ex2]") {
    CHECK(std::is_same_v<widened_t<int>, long long>);
    CHECK(std::is_same_v<widened_t<std::uint8_t>, long long>);
    CHECK(std::is_same_v<widened_t<float>, double>);
    CHECK(std::is_same_v<widened_t<std::string>, std::string>);
}

TEST_CASE("byte_count handles numbers, text and containers", "[ex3]") {
    CHECK(byte_count(std::int32_t{7}) == 4);
    CHECK(byte_count(2.5) == sizeof(double));
    CHECK(byte_count("hello") == 5);
    CHECK(byte_count(std::string("abc")) == 3);
    CHECK(byte_count(std::vector<std::int64_t>{1, 2, 3}) == 24);
}

TEST_CASE("gear trains are computed from the types", "[ex4]") {
    using Train = train_ratio<std::ratio<3, 1>, std::ratio<1, 4>>;
    CHECK(Train::num == 3);
    CHECK(Train::den == 4);
    CHECK(ratio_text<Train>() == "3:4");
    CHECK(ratio_text<train_ratio<std::ratio<2, 3>, std::ratio<3, 4>>>() == "1:2");
    CHECK(speeds_up<std::ratio<3, 2>>);
    CHECK_FALSE(speeds_up<std::ratio<1, 1>>);
    CHECK_FALSE(speeds_up<Train>);
}

TEST_CASE("points subtract and move within one space", "[ex5]") {
    const Offset<Screen> step = Point<Screen>{7, 2} - Point<Screen>{3, 5};
    CHECK(step.dx == 4);
    CHECK(step.dy == -3);
    check_move_point(Point<Screen>{1, 1}, step, 5, -2);
    check_move_point(Point<Map>{0, 0}, Offset<Map>{2, 3}, 2, 3);
}

TEST_CASE("points of different spaces do not mix", "[ex5]") {
    CHECK_FALSE(can_subtract<Point<Screen>, Point<Map>>);
    CHECK_FALSE(can_add<Point<Screen>, Offset<Map>>);
    CHECK(can_add<Point<Screen>, Offset<Screen>>);
}

TEST_CASE("HasArea recognises shapes", "[ex6]") {
    CHECK(HasArea<Square>);
    CHECK(HasArea<Tile>);
    CHECK_FALSE(HasArea<Nameless>);
    CHECK_FALSE(HasArea<int>);
    CHECK_FALSE(HasArea<Changing>);
}

TEST_CASE("total_area accepts shapes only", "[ex6]") {
    CHECK_FALSE(can_total<Nameless>);
    CHECK_FALSE(can_total<int>);
    check_total(std::vector<Square>{{2.0}, {1.5}}, 6.25);
    check_total(std::vector<Tile>{{}, {}}, 8.0);
    check_total(std::vector<Square>{}, 0.0);
}
