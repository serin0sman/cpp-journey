#include "exercises.hpp"

#include <catch2/catch_test_macros.hpp>

#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace {

// Has only operator<, so `largest` cannot rely on anything else.
struct Rank {
    int value;
};
[[maybe_unused]] bool operator<(const Rank& a, const Rank& b) { return a.value < b.value; }

template <class A, class B>
concept can_multiply = requires(A a, B b) { a * b; };

// Templates, so an operator that is still missing fails the test, not the build.
template <class V, class S>
void check_scaled_right(V v, S s, V expected) {
    if constexpr (can_multiply<V, S>) {
        CHECK(v * s == expected);
    } else {
        FAIL("vector * scalar does not compile for this scalar type");
    }
}

template <class V, class S>
void check_scaled_left(S s, V v, V expected) {
    if constexpr (can_multiply<S, V>) {
        CHECK(s * v == expected);
    } else {
        FAIL("scalar * vector does not compile for this scalar type");
    }
}

}  // namespace

TEST_CASE("largest works for several types", "[ex1]") {
    CHECK(largest(std::vector<int>{3, 9, 2}) == std::optional<int>{9});
    CHECK(largest(std::vector<int>{-5, -2, -9}) == std::optional<int>{-2});
    CHECK(largest(std::vector<std::string>{"pear", "apple"}) ==
          std::optional<std::string>{"pear"});
    CHECK_FALSE(largest(std::vector<double>{}).has_value());
}

TEST_CASE("largest needs only operator<", "[ex1]") {
    const auto best = largest(std::vector<Rank>{{2}, {7}, {4}});
    REQUIRE(best.has_value());
    CHECK(best->value == 7);
}

TEST_CASE("repeat takes its count as a template argument", "[ex2]") {
    CHECK(repeat<3>("ab") == "ababab");
    CHECK(repeat<1>("x") == "x");
    CHECK(repeat<0>("x").empty());
    CHECK(repeat<4>("").empty());
}

TEST_CASE("FixedStack holds at most N items", "[ex3]") {
    CHECK(FixedStack<int, 4>::capacity() == 4);
    FixedStack<std::string, 2> stack;
    CHECK(stack.size() == 0);
    CHECK_FALSE(stack.pop().has_value());
    CHECK(stack.push("a"));
    CHECK(stack.push("b"));
    CHECK_FALSE(stack.push("c"));
    CHECK(stack.size() == 2);
    CHECK(stack.pop() == std::optional<std::string>{"b"});
    CHECK(stack.push("d"));
    CHECK(stack.pop() == std::optional<std::string>{"d"});
    CHECK(stack.pop() == std::optional<std::string>{"a"});
    CHECK_FALSE(stack.pop().has_value());
}

TEST_CASE("Describe names the chosen types", "[ex4]") {
    CHECK(Describe<int>::name() == "int");
    CHECK(Describe<double>::name() == "double");
    CHECK(Describe<std::string>::name() == "string");
    CHECK(Describe<char>::name() == "unknown");
}

TEST_CASE("Describe handles any vector, also nested", "[ex4]") {
    CHECK(Describe<std::vector<int>>::name() == "list of int");
    CHECK(Describe<std::vector<std::vector<std::string>>>::name() == "list of list of string");
    CHECK(Describe<std::vector<char>>::name() == "list of unknown");
}

TEST_CASE("Vec2 adds, compares and prints", "[ex5]") {
    const Vec2<int> a{1, 2};
    const Vec2<int> b{10, 20};
    CHECK(a + b == Vec2<int>{11, 22});
    CHECK_FALSE(a == b);
    CHECK_FALSE(a == Vec2<int>{1, 3});
    std::ostringstream out;
    out << a << ' ' << Vec2<double>{2.5, -1.0};
    CHECK(out.str() == "(1, 2) (2.5, -1)");
}

TEST_CASE("Vec2 scales from either side, also by another type", "[ex5]") {
    const Vec2<double> v{1.5, -2.0};
    check_scaled_right(v, 2.0, Vec2<double>{3.0, -4.0});
    check_scaled_right(v, 2, Vec2<double>{3.0, -4.0});
    check_scaled_left(2, v, Vec2<double>{3.0, -4.0});
    check_scaled_left(0.5, v, Vec2<double>{0.75, -1.0});
    check_scaled_right(Vec2<int>{2, 3}, 4, Vec2<int>{8, 12});
}
