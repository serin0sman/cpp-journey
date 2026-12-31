#include "exercises.hpp"

#include <limits>

#include <catch2/catch_test_macros.hpp>

namespace {

constexpr int kMax = std::numeric_limits<int>::max();
constexpr int kMin = std::numeric_limits<int>::min();

ColourError error_for(std::string_view text) {
    INFO("input: '" << std::string(text) << "'");
    try {
        (void)parse_colour(text);
    } catch (const ColourError& error) {
        return error;
    }
    FAIL("expected parse_colour to throw ColourError");
    return ColourError{ColourErrorKind::missing_hash, 999, "not thrown"};
}

void check_error(std::string_view text, ColourErrorKind kind, std::size_t position) {
    INFO("input: '" << std::string(text) << "'");
    const ColourError error = error_for(text);
    CHECK(error.kind() == kind);
    CHECK(error.position() == position);
}

void check_colour(std::string_view text, int red, int green, int blue) {
    INFO("input: '" << std::string(text) << "'");
    const Colour colour = parse_colour(text);
    CHECK(colour.red == red);
    CHECK(colour.green == green);
    CHECK(colour.blue == blue);
}

}  // namespace

TEST_CASE("exercise 1: checked_divide throws instead of misbehaving", "[ex1]") {
    CHECK(checked_divide(10, 2) == 5);
    CHECK(checked_divide(-7, 2) == -3);
    CHECK(checked_divide(0, 5) == 0);
    CHECK(checked_divide(kMin, 1) == kMin);
    CHECK(checked_divide(kMax, -1) == -kMax);
    CHECK_THROWS_AS(checked_divide(1, 0), std::invalid_argument);
    CHECK_THROWS_AS(checked_divide(0, 0), std::invalid_argument);
    CHECK_THROWS_AS(checked_divide(kMin, -1), std::overflow_error);
}

TEST_CASE("exercise 2: try_divide reports failure as empty", "[ex2]") {
    CHECK(try_divide(10, 2) == 5);
    CHECK(try_divide(0, 3) == 0);
    CHECK(try_divide(1, 0) == std::nullopt);
    CHECK(try_divide(kMin, -1) == std::nullopt);
}

TEST_CASE("exercise 3: ColourError carries a kind and a position", "[ex3]") {
    const ColourError error{ColourErrorKind::bad_digit, 4, "no such digit"};
    CHECK(error.kind() == ColourErrorKind::bad_digit);
    CHECK(error.position() == 4);
    CHECK(std::string(error.what()) == "no such digit");

    const ColourError other{ColourErrorKind::wrong_length, 2, "short"};
    CHECK(other.kind() == ColourErrorKind::wrong_length);
    CHECK(other.position() == 2);
}

TEST_CASE("exercise 4: parse_colour reads valid colours", "[ex4]") {
    check_colour("#000000", 0, 0, 0);
    check_colour("#ff8000", 255, 128, 0);
    check_colour("#FfA07a", 255, 160, 122);
    check_colour("#010203", 1, 2, 3);
    check_colour(std::string_view("#123456zz", 7), 0x12, 0x34, 0x56);
}

TEST_CASE("exercise 4: parse_colour reports what is wrong and where", "[ex4]") {
    check_error("", ColourErrorKind::missing_hash, 0);
    check_error("ff8000", ColourErrorKind::missing_hash, 0);
    check_error(" #ff8000", ColourErrorKind::missing_hash, 0);
    check_error("#", ColourErrorKind::wrong_length, 1);
    check_error("#ff8", ColourErrorKind::wrong_length, 4);
    check_error("#zz", ColourErrorKind::wrong_length, 3);
    check_error("#ff800000", ColourErrorKind::wrong_length, 7);
    check_error("#g00000", ColourErrorKind::bad_digit, 1);
    check_error("#12 4x6", ColourErrorKind::bad_digit, 3);
    check_error("#12345-", ColourErrorKind::bad_digit, 6);
}

TEST_CASE("exercise 5: describe_colour turns exceptions into text", "[ex5]") {
    CHECK(describe_colour("#abcdef") == "ok");
    CHECK(describe_colour("abcdef") == "missing_hash at 0");
    CHECK(describe_colour("#abc") == "wrong_length at 4");
    CHECK(describe_colour("#abcdefab") == "wrong_length at 7");
    CHECK(describe_colour("#ab?def") == "bad_digit at 3");
}
