#include "exercises.hpp"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("exercise 1: swap_values changes the caller's variables", "[ex1]") {
    int a = 3;
    int b = 8;
    swap_values(a, b);
    CHECK(a == 8);
    CHECK(b == 3);

    int same = 5;
    swap_values(same, same);
    CHECK(same == 5);
}

TEST_CASE("exercise 2: translate modifies in place", "[ex2]") {
    Point p{1, 2};
    translate(p, 10, -5);
    CHECK(p.x == 11);
    CHECK(p.y == -3);
}

TEST_CASE("exercise 2: translated returns a copy", "[ex2]") {
    const Point original{1, 2};
    const Point moved = translated(original, 10, -5);
    CHECK(moved.x == 11);
    CHECK(moved.y == -3);
    CHECK(original.x == 1);
    CHECK(original.y == 2);
}

TEST_CASE("exercise 3: min_max returns two results in one struct", "[ex3]") {
    const int mixed[] = {3, -1, 9, 0};
    const auto [low, high] = min_max(mixed, 4);
    CHECK(low == -1);
    CHECK(high == 9);

    const int negative[] = {-5, -2, -9};
    CHECK(min_max(negative, 3).min == -9);
    CHECK(min_max(negative, 3).max == -2);

    const int one[] = {7};
    CHECK(min_max(one, 1).min == 7);
    CHECK(min_max(one, 1).max == 7);

    // Only the first `size` elements count.
    CHECK(min_max(mixed, 2).max == 3);
}

TEST_CASE("exercise 4: find_first returns a pointer or nullptr", "[ex4]") {
    int data[] = {4, 7, 7, 1};
    CHECK(find_first(data, 4, 4) == &data[0]);
    CHECK(find_first(data, 4, 7) == &data[1]);
    CHECK(find_first(data, 4, 2) == nullptr);
    CHECK(find_first(data, 3, 1) == nullptr);
    CHECK(find_first(nullptr, 0, 1) == nullptr);

    int* hit = find_first(data, 4, 1);
    REQUIRE(hit != nullptr);
    *hit = 100;
    CHECK(data[3] == 100);
}

TEST_CASE("exercise 5: farther_from_origin returns one of its arguments", "[ex5]") {
    Point near{1, 1};
    Point far{-3, 0};
    CHECK(&farther_from_origin(near, far) == &far);
    CHECK(&farther_from_origin(far, near) == &far);

    Point first{3, 4};
    Point second{0, -5};
    CHECK(&farther_from_origin(first, second) == &first);
    CHECK(&farther_from_origin(second, first) == &second);

    farther_from_origin(near, far).x = 50;
    CHECK(far.x == 50);
    CHECK(near.x == 1);

    Point big{1'000'000'000, 1'000'000'000};
    Point small{1, 0};
    CHECK(&farther_from_origin(small, big) == &big);
    Point wide{100'000, 0};
    Point short_one{0, 30'000};
    CHECK(&farther_from_origin(short_one, wide) == &wide);
}
