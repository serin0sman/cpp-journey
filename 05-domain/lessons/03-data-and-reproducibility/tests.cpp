#include "exercises.hpp"

#include <charconv>
#include <numbers>
#include <sstream>

#include <catch2/catch_test_macros.hpp>

namespace {

std::size_t csv_error_line(const std::string& text) {
    INFO("input: " << text);
    std::istringstream in{text};
    try {
        (void)read_csv(in);
    } catch (const CsvError& error) {
        return error.line();
    }
    FAIL("expected CsvError");
    return 0;
}

Manifest parse(const std::string& text) {
    std::istringstream in{text};
    return read_manifest(in);
}

}  // namespace

TEST_CASE("exercise 1: rows and columns", "[ex1]") {
    const std::vector<Reading> rows{{1, 0.5, 2.0}, {2, 1.5, -3.0}};
    const Columns columns = to_columns(rows);
    CHECK(columns.sensor == std::vector<int>{1, 2});
    CHECK(columns.time == std::vector<double>{0.5, 1.5});
    CHECK(columns.value == std::vector<double>{2.0, -3.0});
    const auto back = to_rows(columns);
    REQUIRE(back.size() == 2);
    CHECK(back[1].sensor == 2);
    CHECK(back[1].time == 1.5);
    CHECK(back[1].value == -3.0);
    CHECK_THROWS_AS(to_rows(Columns{{1}, {1.0}, {}}), std::invalid_argument);
}

TEST_CASE("exercise 2: format_double round-trips", "[ex2]") {
    for (double value : {0.0, 0.1, 1.0 / 3.0, std::numbers::pi, 100000000.1, 1e300, -2.5e-200}) {
        const std::string text = format_double(value);
        INFO("text: " << text);
        double back = -1.0;
        const auto result = std::from_chars(text.data(), text.data() + text.size(), back);
        CHECK(result.ec == std::errc{});
        CHECK(result.ptr == text.data() + text.size());
        CHECK(back == value);
    }
}

TEST_CASE("exercise 3: CSV", "[ex3]") {
    const Columns columns{{7, -2}, {0.1, 2.0}, {1.0 / 3.0, -4e-9}};
    std::stringstream file;
    write_csv(file, columns);
    CHECK(file.str().starts_with("sensor,time,value\n7,"));
    CHECK(file.str().ends_with("\n"));
    const Columns back = read_csv(file);
    CHECK(back.sensor == columns.sensor);
    CHECK(back.time == columns.time);
    CHECK(back.value == columns.value);

    std::istringstream empty{"sensor,time,value\n"};
    CHECK(read_csv(empty).sensor.empty());

    CHECK(csv_error_line("") == 1);
    CHECK(csv_error_line("id,time,value\n") == 1);
    CHECK(csv_error_line("sensor,time,value\n1,2\n") == 2);
    CHECK(csv_error_line("sensor,time,value\n1,2,3\n1,2,3,4\n") == 3);
    CHECK(csv_error_line("sensor,time,value\n1,2,3x\n") == 2);
    CHECK(csv_error_line("sensor,time,value\n1.5,2,3\n") == 2);
    CHECK(csv_error_line("sensor,time,value\n1,,3\n") == 2);
}

TEST_CASE("exercise 4: manifest", "[ex4]") {
    const Manifest manifest{{"seed", "5"}, {"command", "run --fast=yes"}};
    std::ostringstream out;
    write_manifest(out, manifest);
    CHECK(out.str() == "command=run --fast=yes\nseed=5\n");
    CHECK(parse(out.str()) == manifest);
    CHECK(parse("# note\n\na=\n") == Manifest{{"a", ""}});
    CHECK_THROWS_AS(parse("oops\n"), std::invalid_argument);
    CHECK_THROWS_AS(parse("=1\n"), std::invalid_argument);
    CHECK_THROWS_AS(parse("a=1\na=2\n"), std::invalid_argument);
}

TEST_CASE("exercise 5: seeded noise", "[ex5]") {
    const std::vector<double> first = noise(5, 1000);
    REQUIRE(first.size() == 1000);
    CHECK(first == noise(5, 1000));
    CHECK(first != noise(6, 1000));
    for (double value : first) {
        REQUIRE(value >= -1.0);
        REQUIRE(value < 1.0);
    }
    const std::vector<double> shorter = noise(5, 10);
    CHECK(shorter == std::vector<double>(first.begin(), first.begin() + 10));
    CHECK(noise_from_manifest({{"seed", "5"}, {"count", "10"}}) == shorter);
    CHECK_THROWS_AS(noise_from_manifest({{"seed", "5"}}), std::invalid_argument);
    CHECK_THROWS_AS(noise_from_manifest({{"seed", "5x"}, {"count", "1"}}), std::invalid_argument);
    CHECK_THROWS_AS(noise_from_manifest({{"seed", "5"}, {"count", "-1"}}), std::invalid_argument);
}
