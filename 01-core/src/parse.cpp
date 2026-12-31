#include <quantity/parse.hpp>

#include <stdexcept>

namespace quantity::detail {

// YOUR TASK: implement parse_text below.
//
// Follow the grammar, error kinds and positions documented at the top of
// include/quantity/parse.hpp. The tests in tests/test_parse.cpp are the
// detailed spec, including:
//   * numbers with signs, decimals and exponents;
//   * unit expressions with `*`, `/`, implicit (whitespace) multiplication and
//     signed integer exponents, left-associative;
//   * scale factors applied as ratio^exponent;
//   * every ParseErrorKind with its position and message requirement.
//
// Suggested shape (yours to change):
//   1. skip whitespace; scan a number (std::from_chars on a double is a good
//      fit; check it consumed a valid, finite token);
//      careful: std::from_chars rejects a leading '+', for double and int
//      alike, and this grammar allows one on the number and on an exponent;
//   2. if at end, return a dimensionless value;
//   3. loop over factors, tracking the accumulated base-dimension exponents
//      (std::array<int, 7>) and the accumulated SI scale;
//   4. look each symbol up in kUnitCatalog, apply the exponent, move on;
//   5. reject anything left over as unexpected_token.
// Remember to throw ParseError with the documented kind, position and a
// message containing the required words ("number", "unit", "exponent",
// "unexpected").
ParsedValue parse_text(std::string_view) {
    throw std::logic_error(
        "TODO: implement quantity::detail::parse_text (see parse.hpp for the grammar)");
}

}  // namespace quantity::detail
