#include "exercises.hpp"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("exercise 1: seconds_in adds up hours, minutes and seconds", "[ex1]") {
    CHECK(seconds_in(0, 0, 0) == 0);
    CHECK(seconds_in(1, 0, 0) == 3600);
    CHECK(seconds_in(2, 3, 4) == 7384);
    CHECK(seconds_in(0, 90, 0) == 5400);
}

TEST_CASE("exercise 2: square, defined in the header", "[ex2]") {
    CHECK(square(0) == 0);
    CHECK(square(7) == 49);
    CHECK(square(-3) == 9);
}

TEST_CASE("exercise 3: two line_total functions in two namespaces", "[ex3]") {
    CHECK(shop::line_total(250, 4) == 1000);
    CHECK(shop::line_total(100, 20) == 2000);
    CHECK(shop::bulk::line_total(250, 4) == 1000);
    CHECK(shop::bulk::line_total(100, 9) == 900);
    CHECK(shop::bulk::line_total(100, 10) == 900);
    CHECK(shop::bulk::line_total(99, 11) == 981);
}

TEST_CASE("exercise 4: tally remembers its total between calls", "[ex4]") {
    CHECK(tally::total() == 0);
    tally::add(5);
    tally::add(7);
    CHECK(tally::total() == 12);
    tally::add(-2);
    CHECK(tally::total() == 10);
}
