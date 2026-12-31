#include "exercises.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <string>
#include <vector>

using Catch::Matchers::WithinAbs;

namespace {

std::vector<Book> shelf() {
    return {{"B2", "Zebra", 9.5, 1}, {"A1", "Moon", 20.25, 2}, {"C3", "Apple", 9.5, 3}};
}

}  // namespace

TEST_CASE("count_longer_than uses the limit it is given", "[ex1]") {
    const std::vector<std::string> words{"a", "abc", "abcd", "abcdefgh"};
    CHECK(count_longer_than(words, 3) == 2);
    CHECK(count_longer_than(words, 0) == 4);
    CHECK(count_longer_than(words, 8) == 0);
    CHECK(count_longer_than({}, 1) == 0);
}

TEST_CASE("find_by_code returns the matching book or nothing", "[ex2]") {
    const auto found = find_by_code(shelf(), "C3");
    REQUIRE(found.has_value());
    CHECK(found->title == "Apple");
    CHECK(found->copies == 3);
    CHECK_FALSE(find_by_code(shelf(), "Z9").has_value());
    CHECK_FALSE(find_by_code(shelf(), "C").has_value());
    CHECK_FALSE(find_by_code({}, "A1").has_value());
}

TEST_CASE("sort_for_shelf orders by price, then by title", "[ex3]") {
    std::vector<Book> books = shelf();
    sort_for_shelf(books);
    REQUIRE(books.size() == 3);
    CHECK(books[0].title == "Moon");
    CHECK(books[1].title == "Apple");
    CHECK(books[2].title == "Zebra");
}

TEST_CASE("stock_value keeps the fractions", "[ex4]") {
    CHECK_THAT(stock_value(shelf()), WithinAbs(78.5, 1e-9));
    CHECK_THAT(stock_value({{"x", "x", 0.25, 3}}), WithinAbs(0.75, 1e-9));
    CHECK_THAT(stock_value({}), WithinAbs(0.0, 1e-9));
}

TEST_CASE("counters count independently", "[ex5]") {
    auto a = make_counter(5);
    auto b = make_counter(100);
    CHECK(a() == 5);
    CHECK(a() == 6);
    CHECK(b() == 100);
    CHECK(a() == 7);
    CHECK(b() == 101);
}

TEST_CASE("even_squares filters, then squares", "[ex6]") {
    CHECK(even_squares({1, 2, 3, 4, 5, 6}) == std::vector<int>{4, 16, 36});
    CHECK(even_squares({-2, 7, 0}) == std::vector<int>{4, 0});
    CHECK(even_squares({1, 3}).empty());
    CHECK(even_squares({}).empty());
}
