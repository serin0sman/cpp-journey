// Parser acceptance tests: valid expressions, scaling, associativity and every
// ParseErrorKind with its position and message requirement.
//
// The grammar and error contract live at the top of include/quantity/parse.hpp.
// The implementation is `quantity::detail::parse_text` in src/parse.cpp.

#include <quantity/parse.hpp>
#include <quantity/units.hpp>

#include <string>
#include <string_view>
#include <type_traits>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

using namespace quantity;
using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinRel;

namespace {

static_assert(std::is_same_v<decltype(parse_quantity<Velocity>("1 m/s")), Quantity<Velocity>>);
static_assert(std::is_same_v<decltype(parse_quantity<Dimensionless>("1")),
                             Quantity<Dimensionless>>);

template <class Dim>
ParseError caught_parse_error(std::string_view text) {
    INFO("input: '" << std::string(text) << "'");
    try {
        (void)parse_quantity<Dim>(text);
    } catch (const ParseError& error) {
        return error;
    }
    FAIL("expected parse_quantity to throw ParseError");
    return ParseError(ParseErrorKind::invalid_number, 0, "no ParseError was thrown");
}

bool contains(const ParseError& error, std::string_view needle) {
    return std::string_view(error.what()).find(needle) != std::string_view::npos;
}

}  // namespace

TEST_CASE("parser accepts numbers, signs and exponents", "[parse]") {
    CHECK_THAT(parse_quantity<Dimensionless>("42").value(), WithinRel(42.0, 1e-12));
    CHECK_THAT(parse_quantity<Dimensionless>("3.5").value(), WithinRel(3.5, 1e-12));
    CHECK_THAT(parse_quantity<Dimensionless>("1e3").value(), WithinRel(1000.0, 1e-12));
    CHECK_THAT(parse_quantity<Dimensionless>("1.5e-3").value(), WithinRel(0.0015, 1e-12));
    CHECK_THAT(parse_quantity<Length>("-2.5 m").value(), WithinRel(-2.5, 1e-12));
    CHECK_THAT(parse_quantity<Length>("+2.5 m").value(), WithinRel(2.5, 1e-12));
    CHECK_THAT(parse_quantity<Length>(".5 m").value(), WithinRel(0.5, 1e-12));
    CHECK_THAT(parse_quantity<Length>("1. m").value(), WithinRel(1.0, 1e-12));
    CHECK_THAT(parse_quantity<Length>("1.5m").value(), WithinRel(1.5, 1e-12));
    CHECK_THAT(parse_quantity<Length>("  2.25 m  ").value(), WithinRel(2.25, 1e-12));
}

TEST_CASE("parser applies unit scale factors", "[parse]") {
    CHECK_THAT(parse_quantity<Length>("2.5 km").value(), WithinRel(2500.0, 1e-12));
    CHECK_THAT(parse_quantity<Length>("150 cm").value(), WithinRel(1.5, 1e-12));
    CHECK_THAT(parse_quantity<Length>("250 mm").value(), WithinRel(0.25, 1e-12));
    CHECK_THAT(parse_quantity<Time>("5 ms").value(), WithinRel(0.005, 1e-12));
    CHECK_THAT(parse_quantity<Time>("2 min").value(), WithinRel(120.0, 1e-12));
    CHECK_THAT(parse_quantity<Time>("1 h").value(), WithinRel(3600.0, 1e-12));
    CHECK_THAT(parse_quantity<Time>("2 d").value(), WithinRel(172800.0, 1e-12));
    CHECK_THAT(parse_quantity<Mass>("500 g").value(), WithinRel(0.5, 1e-12));
    CHECK_THAT(parse_quantity<Mass>("2 kg").value(), WithinRel(2.0, 1e-12));
}

TEST_CASE("parser composes unit expressions", "[parse]") {
    CHECK_THAT(parse_quantity<Velocity>("9.81 m/s").value(), WithinRel(9.81, 1e-12));
    CHECK_THAT(parse_quantity<Acceleration>("9.81 m/s^2").value(), WithinRel(9.81, 1e-12));
    CHECK_THAT(parse_quantity<Velocity>("3.6 km/h").value(), WithinRel(1.0, 1e-12));
    CHECK_THAT(parse_quantity<Force>("10 kg*m/s^2").value(), WithinRel(10.0, 1e-12));
    CHECK_THAT(parse_quantity<Force>("1 kg m / s^2").value(), WithinRel(1.0, 1e-12));
    CHECK_THAT(parse_quantity<Force>("1 kg m s^-2").value(), WithinRel(1.0, 1e-12));
    CHECK_THAT(parse_quantity<Energy>("1 kg*m^2/s^2").value(), WithinRel(1.0, 1e-12));
    CHECK_THAT(parse_quantity<Energy>("1 kg m^2 s^-2").value(), WithinRel(1.0, 1e-12));
    CHECK_THAT(parse_quantity<Power>("1 kg*m^2/s^3").value(), WithinRel(1.0, 1e-12));
    CHECK_THAT(parse_quantity<Frequency>("2 s^-1").value(), WithinRel(2.0, 1e-12));
    CHECK_THAT(parse_quantity<Length>("2 m^1").value(), WithinRel(2.0, 1e-12));
}

TEST_CASE("parser associativity and implicit multiplication", "[parse]") {
    // (kg / m) / s^2 == kg / (m * s^2): Pressure, not a mismatch.
    CHECK_THAT(parse_quantity<Pressure>("10 kg/m/s^2").value(), WithinRel(10.0, 1e-12));
    // (m / s) * s == m: Length, not a mismatch.
    CHECK_THAT(parse_quantity<Length>("2 m/s*s").value(), WithinRel(2.0, 1e-12));
    // Whitespace alone means multiplication.
    CHECK_THAT(parse_quantity<Velocity>("3 m s^-1").value(), WithinRel(3.0, 1e-12));
    CHECK_THAT(parse_quantity<Force>("2 kg m s^-2").value(), WithinRel(2.0, 1e-12));
}

TEST_CASE("parser rejects a dimension that does not match the expected type",
          "[parse][errors]") {
    const ParseError mismatch = caught_parse_error<Velocity>("9.81 m/s^2");
    CHECK(mismatch.kind() == ParseErrorKind::dimension_mismatch);
    CHECK(mismatch.position() == 0);
    CHECK(contains(mismatch, "dimension mismatch"));
    CHECK(contains(mismatch, "Velocity"));
    CHECK(contains(mismatch, "m/s^2"));

    const ParseError dimensionless = caught_parse_error<Length>("1.5");
    CHECK(dimensionless.kind() == ParseErrorKind::dimension_mismatch);
    CHECK(contains(dimensionless, "Length"));
    CHECK(contains(dimensionless, "dimensionless"));

    const ParseError wrong_base = caught_parse_error<Time>("2 m");
    CHECK(wrong_base.kind() == ParseErrorKind::dimension_mismatch);
    CHECK(contains(wrong_base, "Time"));
    CHECK(contains(wrong_base, "parsed m"));
}

TEST_CASE("parser reports unknown units with position", "[parse][errors]") {
    const ParseError unknown = caught_parse_error<Length>("1.5 furlong");
    CHECK(unknown.kind() == ParseErrorKind::unknown_unit);
    CHECK(unknown.position() == 4);
    CHECK(contains(unknown, "furlong"));

    const ParseError unknown_in_product = caught_parse_error<Force>("2 kg*blob/s^2");
    CHECK(unknown_in_product.kind() == ParseErrorKind::unknown_unit);
    CHECK(unknown_in_product.position() == 5);
    CHECK(contains(unknown_in_product, "blob"));
}

TEST_CASE("parser reports invalid numbers", "[parse][errors]") {
    const ParseError letters = caught_parse_error<Length>("abc");
    CHECK(letters.kind() == ParseErrorKind::invalid_number);
    CHECK(letters.position() == 0);
    CHECK(contains(letters, "number"));

    const ParseError empty = caught_parse_error<Length>("");
    CHECK(empty.kind() == ParseErrorKind::invalid_number);
    CHECK(empty.position() == 0);

    const ParseError whitespace = caught_parse_error<Length>("   ");
    CHECK(whitespace.kind() == ParseErrorKind::invalid_number);
    CHECK(whitespace.position() == 3);

    const ParseError sign_only = caught_parse_error<Length>("-");
    CHECK(sign_only.kind() == ParseErrorKind::invalid_number);
    CHECK(sign_only.position() == 0);

    const ParseError leading_space = caught_parse_error<Length>("   abc");
    CHECK(leading_space.kind() == ParseErrorKind::invalid_number);
    CHECK(leading_space.position() == 3);

    const ParseError overflow = caught_parse_error<Length>("1e999 m");
    CHECK(overflow.kind() == ParseErrorKind::invalid_number);
    CHECK(overflow.position() == 0);
    CHECK(contains(overflow, "number"));
}

TEST_CASE("parser reports malformed exponents", "[parse][errors]") {
    const ParseError missing = caught_parse_error<Acceleration>("1.5 m/s^");
    CHECK(missing.kind() == ParseErrorKind::malformed_exponent);
    CHECK(missing.position() == 8);
    CHECK(contains(missing, "exponent"));

    const ParseError junk = caught_parse_error<Acceleration>("1.5 m/s^x");
    CHECK(junk.kind() == ParseErrorKind::malformed_exponent);
    CHECK(junk.position() == 8);
    CHECK(contains(junk, "exponent"));

    const ParseError sign_only = caught_parse_error<Acceleration>("1.5 m/s^-");
    CHECK(sign_only.kind() == ParseErrorKind::malformed_exponent);
    CHECK(sign_only.position() == 8);
}

TEST_CASE("parser rejects unexpected tokens and trailing input", "[parse][errors]") {
    const ParseError trailing = caught_parse_error<Length>("1.5 m!!");
    CHECK(trailing.kind() == ParseErrorKind::unexpected_token);
    CHECK(trailing.position() == 5);
    CHECK(contains(trailing, "unexpected"));

    const ParseError second_number = caught_parse_error<Length>("1.5 2");
    CHECK(second_number.kind() == ParseErrorKind::unexpected_token);
    CHECK(second_number.position() == 4);

    const ParseError dangling_div = caught_parse_error<Length>("1.5 m/");
    CHECK(dangling_div.kind() == ParseErrorKind::unexpected_token);
    CHECK(dangling_div.position() == 6);

    const ParseError leading_slash = caught_parse_error<Velocity>("1.5 /s");
    CHECK(leading_slash.kind() == ParseErrorKind::unexpected_token);
    CHECK(leading_slash.position() == 4);
}
