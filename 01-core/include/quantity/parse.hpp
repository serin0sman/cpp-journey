#pragma once

// Parsing quantities from text, e.g. `parse_quantity<Acceleration>("9.81 m/s^2")`.
//
// What is provided
// ----------------
//   * `ParseError` and its `ParseErrorKind` / `position()` API.
//   * `parse_quantity<Dim>`: calls the parser, checks the parsed dimension
//     against `Dim`, and throws `ParseError{dimension_mismatch}` with a message
//     that names both the expected and the parsed dimension. This is the
//     dimension-check half of R5; keep its behaviour.
//
// What is yours
// -------------
//   * `detail::parse_text` in `src/parse.cpp`: the actual scanner/parser. It
//     must implement the grammar, scale factors, error kinds and positions
//     below. You may add helpers or split it up, but keep the public
//     `parse_quantity` contract.
//
// Error policy (fixed by the scaffold)
// ------------------------------------
// Parsing reports failure by throwing `quantity::ParseError`, a
// `std::runtime_error` carrying a machine-readable `kind()` and a byte
// `position()` in the input. It never silently coerces: an unknown unit, a
// malformed number/exponent, trailing junk, or a dimension mismatch all throw.
// (C++20 has no `std::expected`; if you want to compare against a result type,
// do it in `docs/decisions.md`, but the acceptance tests expect exceptions.)
//
// Grammar
// -------
// Whitespace is spaces/tabs (and other `std::isspace` bytes). Leading and
// trailing whitespace is ignored.
//
//   quantity    := ws* number ( ws* unit_expr )? ws*
//   number      := sign? ( digits ( '.' digits? )? | '.' digits ) exponent?
//   sign        := '+' | '-'
//   exponent    := ('e' | 'E') sign? digits          -- must be finite
//   unit_expr   := factor ( sep factor )*
//   sep         := ws* ('*' | '/') ws*  |  ws+        -- '/' or '*' is optional;
//                                                      -- whitespace alone means
//                                                      -- multiplication
//   factor      := symbol ( '^' sign? digits )?      -- no whitespace inside a factor
//   symbol      := one of the symbols in `kUnitCatalog` (case-sensitive, letters only)
//
// Details and examples
// --------------------
//   * The number is mandatory and comes first. A unit expression may be empty:
//     "42" and "3.5" parse as dimensionless quantities.
//   * A unit expression is left-associative. `/` binds only the next factor:
//       "m/s^2"    == m / (s^2)            (Acceleration)
//       "kg/m/s^2" == (kg / m) / s^2       (Pressure, == kg / (m * s^2))
//       "m/s*s"    == (m / s) * s          (Length)
//     Chained divisions are therefore read as a denominator product, and the
//     canonical output of `to_string` re-parses correctly.
//   * `*` and whitespace both multiply: "kg*m/s^2", "kg m / s^2" and
//     "kg m s^-2" are the same unit expression.
//   * Exponents are signed integers: "^2", "^-1", "^+3". No fractional powers.
//     Whitespace is not allowed inside a factor, so "s^ 2" is malformed.
//   * Number and unit expression may be separated by whitespace or not:
//     "9.81 m/s^2" and "9.81m/s^2" are both accepted.
//   * Unit symbols are matched as the longest run of ASCII letters, so "ms" is
//     millisecond while "m s" is metre * second, and "kgm" is an unknown unit
//     (not "kg * m").
//   * The numeric value must be finite; overflow to infinity is invalid.
//
// Error kinds and positions
// -------------------------
// `position()` is a byte offset into the input. The tests in
// tests/test_parse.cpp pin these values down.
//
//   invalid_number
//       The input does not start with a valid number, or the numeric token is
//       not a finite double. position = index of the first non-whitespace
//       character (or text.size() if the input is empty/all whitespace).
//       Examples: "", "   ", "abc", "-", "1e999 m".
//   unknown_unit
//       A symbol in a unit expression is not in `kUnitCatalog`.
//       position = index of the symbol's first character; the message must
//       contain the offending symbol (e.g. "unknown unit 'furlong'").
//       Example: "1.5 furlong" -> position 4.
//   malformed_exponent
//       '^' is not followed by a signed integer. position = index of the first
//       character after '^' (or text.size() if '^' ends the input); the message
//       must contain the word "exponent".
//       Examples: "1.5 m^" -> position 6; "1.5 m^x" -> position 6.
//   unexpected_token
//       Input appears where no unit factor can start, or after a complete
//       expression (trailing junk). position = index of the offending byte
//       (or text.size() when a factor is missing after '*' or '/'); the
//       message must contain the word "unexpected".
//       Examples: "1.5 m!!" -> position 5; "1.5 2" -> position 4;
//                 "1.5 m/" -> position 6.
//   dimension_mismatch
//       The expression parsed cleanly but its base-dimension exponents do not
//       equal `Dim`'s. Thrown by `parse_quantity`, not by `parse_text`.
//       position = 0; the message has the form
//         "dimension mismatch: expected <name>, parsed <expr>"
//       where <name> is `dimension_name<Dim>()` and <expr> is the canonical
//       unit expression (or "dimensionless").
//       Example: parse_quantity<Velocity>("9.81 m/s^2") ->
//         "dimension mismatch: expected Velocity, parsed m/s^2".
//
// Scale factors
// -------------
// The parser multiplies the numeric value by `ratio^exponent` for every unit
// factor, so `parse_quantity<Velocity>("3.6 km/h")` is `1.0` m/s in SI.
// Returned quantities are always in SI base units.

#include <array>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>

#include <quantity/io.hpp>
#include <quantity/units.hpp>

namespace quantity {

/// The category of a parse failure. See the file comment for when each is used.
enum class ParseErrorKind {
    invalid_number,
    unknown_unit,
    malformed_exponent,
    unexpected_token,
    dimension_mismatch,
};

/// Thrown by `parse_quantity` / `detail::parse_text`.
class ParseError : public std::runtime_error {
public:
    ParseError(ParseErrorKind kind, std::size_t position, const std::string& message)
        : std::runtime_error(message), kind_(kind), position_(position) {}

    /// Category of the failure.
    ParseErrorKind kind() const noexcept { return kind_; }

    /// Byte offset in the input where the failure was detected (see above).
    std::size_t position() const noexcept { return position_; }

private:
    ParseErrorKind kind_;
    std::size_t position_;
};

namespace detail {

/// Result of scanning and parsing a quantity expression.
struct ParsedValue {
    double si_value = 0.0;
    std::array<int, 7> exponents{};  // {L, M, T, I, Th, N, J}
};

/// Parse `text` into an SI value plus base-dimension exponents.
///
/// This is the implementation task: it must follow the grammar and error
/// contract in the file comment, and is implemented in `src/parse.cpp` (TODO
/// stub). `parse_quantity<Dim>` (below) calls it and then checks the dimension.
ParsedValue parse_text(std::string_view text);

}  // namespace detail

/// Parse `text` as a quantity of dimension `Dim`, e.g.
/// `parse_quantity<Acceleration>("9.81 m/s^2")` or
/// `parse_quantity<Length>("2.5 km")`.
///
/// On success returns a `Quantity<Dim>` with its value in SI base units.
/// Throws `ParseError` on any failure: see the grammar/error contract in the
/// file comment. In particular, a syntactically valid expression whose
/// dimension is not `Dim` throws `ParseErrorKind::dimension_mismatch`.
template <class Dim>
Quantity<Dim> parse_quantity(std::string_view text) {
    const detail::ParsedValue parsed = detail::parse_text(text);
    if (parsed.exponents != dimension_exponents<Dim>()) {
        const bool parsed_is_dimensionless = parsed.exponents == std::array<int, 7>{};
        throw ParseError(
            ParseErrorKind::dimension_mismatch, 0,
            "dimension mismatch: expected " + std::string(dimension_name<Dim>()) +
                ", parsed " +
                (parsed_is_dimensionless ? std::string("dimensionless")
                                         : detail::unit_expression(parsed.exponents)));
    }
    return Quantity<Dim>{parsed.si_value};
}

}  // namespace quantity
