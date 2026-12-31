#include "exercises.hpp"

#include <catch2/catch_test_macros.hpp>

#include <optional>
#include <string>
#include <string_view>
#include <vector>

using Pieces = std::vector<std::string_view>;

namespace {

std::optional<std::size_t> error_position(std::string_view text) {
    try {
        (void)parse_duration(text);
    } catch (const DurationError& error) {
        return error.position();
    }
    return std::nullopt;  // accepted
}

}  // namespace

TEST_CASE("trim removes whitespace at both ends only", "[ex1]") {
    CHECK(trim("  a b \t\n") == "a b");
    CHECK(trim("abc") == "abc");
    CHECK(trim("   ").empty());
    CHECK(trim("").empty());
}

TEST_CASE("trim returns a view into the input", "[ex1]") {
    const std::string text = "  middle  ";
    const std::string_view result = trim(text);
    REQUIRE(result == "middle");
    CHECK(result.data() == text.data() + 2);
}

TEST_CASE("parse_int accepts exactly one int", "[ex2]") {
    CHECK(parse_int("12") == std::optional<int>{12});
    CHECK(parse_int("-3") == std::optional<int>{-3});
    CHECK(parse_int("0") == std::optional<int>{0});
    for (std::string_view bad : {"", " 12", "12 ", "12x", "x", "+12", "-", "1.5", "99999999999"}) {
        CAPTURE(bad);
        CHECK_FALSE(parse_int(bad).has_value());
    }
    CHECK(parse_int(std::string_view("4567").substr(0, 2)) == std::optional<int>{45});
}

TEST_CASE("split keeps empty pieces", "[ex3]") {
    CHECK(split("a,bb,c", ',') == Pieces{"a", "bb", "c"});
    CHECK(split("a,,b", ',') == Pieces{"a", "", "b"});
    CHECK(split(",x,", ',') == Pieces{"", "x", ""});
    CHECK(split("", ',') == Pieces{""});
    CHECK(split("a b", ' ') == Pieces{"a", "b"});
}

TEST_CASE("format_readings uses default stream formatting", "[ex4]") {
    CHECK(format_readings({3.0, 9.81, 1e-18}) == "[3, 9.81, 1e-18]");
    CHECK(format_readings({-0.5}) == "[-0.5]");
    CHECK(format_readings({}) == "[]");
}

TEST_CASE("format_duration leaves out zero parts", "[ex5]") {
    CHECK(format_duration(5415) == "1h30m15s");
    CHECK(format_duration(3600) == "1h");
    CHECK(format_duration(61) == "1m1s");
    CHECK(format_duration(3605) == "1h5s");
    CHECK(format_duration(0) == "0s");
}

TEST_CASE("parse_duration adds up the groups", "[ex6]") {
    CHECK(parse_duration("1h30m15s") == 5415);
    CHECK(parse_duration("90s") == 90);
    CHECK(parse_duration("2m2m") == 240);
    CHECK(parse_duration("5s1h") == 3605);
    CHECK(parse_duration("0h") == 0);
    CHECK(parse_duration("2147483647s") == 2147483647);
    for (int seconds : {0, 1, 59, 60, 3599, 3600, 3661, 86399}) {
        CAPTURE(seconds);
        CHECK(parse_duration(format_duration(seconds)) == seconds);
    }
}

TEST_CASE("parse_duration reports where the input is wrong", "[ex6]") {
    CHECK(error_position("") == std::optional<std::size_t>{0});
    CHECK(error_position("h") == std::optional<std::size_t>{0});
    CHECK(error_position("-5s") == std::optional<std::size_t>{0});
    CHECK(error_position(" 5s") == std::optional<std::size_t>{0});
    CHECK(error_position("1h m") == std::optional<std::size_t>{2});
    CHECK(error_position("15") == std::optional<std::size_t>{2});
    CHECK(error_position("1h15") == std::optional<std::size_t>{4});
    CHECK(error_position("10x") == std::optional<std::size_t>{2});
    CHECK(error_position("1h99999999999s") == std::optional<std::size_t>{2});
}

TEST_CASE("parse_duration refuses a total that does not fit in an int", "[ex6]") {
    CHECK(error_position("1000000h") == std::optional<std::size_t>{0});      // one group
    CHECK(error_position("1s1000000h") == std::optional<std::size_t>{2});
    CHECK(error_position("2147483647s1s") == std::optional<std::size_t>{11});  // the sum
    CHECK(error_position("1h2147483647s") == std::optional<std::size_t>{2});
}
