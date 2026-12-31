#pragma once

// Formatting quantities in canonical SI base units.
//
// What is provided
// ----------------
//   * `detail::unit_expression(exponents)`: the canonical unit expression for a
//     base-dimension exponent array, implemented in `src/io.cpp`. It is shared
//     with the parser's dimension-mismatch diagnostics so both speak the same
//     language.
//
// What is yours
// -------------
//   * `to_string(q)`: format the value and append the unit expression. TODO.
//   * `operator<<` is a one-line wrapper around `to_string` (provided).
//
// Canonical unit expression
// -------------------------
// Base units are emitted in the order kg, m, s, A, K, mol, cd:
//   * positive exponents first, joined with `*` (`kg*m`, `m^2`);
//   * then each negative exponent as a separate `/unit` or `/unit^n`
//     (`m/s`, `kg*m/s^2`, `kg/m/s^2`);
//   * if there is no positive exponent, the negative ones are written with
//     signed exponents joined with `*` (`s^-1`, `kg^-1*m^-1`);
//   * a dimensionless quantity has the empty expression.
// The result is deliberately left-associative and re-parseable by
// `parse_quantity`: `kg/m/s^2` means `(kg/m)/s^2`. Examples:
//
//   to_string(3.0_m)                            -> "3 m"
//   to_string(9.81_m / 1.0_s)                   -> "9.81 m/s"
//   to_string(2.0_m * 3.0_m)                    -> "6 m^2"
//   to_string(1.0_kg * 1.0_m / (1.0_s * 1.0_s)) -> "1 kg*m/s^2"   (Force)
//   to_string(1.0_kg / (1.0_m * 1.0_s * 1.0_s)) -> "1 kg/m/s^2"   (Pressure)
//   to_string(1.0 / 2.0_s)                      -> "0.5 s^-1"     (Frequency)
//   to_string(Quantity<Dimensionless>{4.0})     -> "4"
//   to_string(1.0_km)                           -> "1000 m"       (canonical SI)
//
// Number formatting: the value is formatted with a default-configured
// `std::ostringstream` (`os << q.value()`), so `3.0` prints as "3", `9.81` as
// "9.81" and very small values in scientific notation. That is the contract
// the tests rely on for double and float representations.

#include <array>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

#include <quantity/units.hpp>

namespace quantity {

namespace detail {

/// Canonical SI unit expression for the exponent array {L, M, T, I, Th, N, J},
/// as specified in the file comment. Implemented in `src/io.cpp` (provided).
std::string unit_expression(const std::array<int, 7>& exponents);

}  // namespace detail

/// Format a quantity in SI base units: `<value>` for dimensionless quantities,
/// `<value> <unit-expression>` otherwise. See the file comment for the exact
/// formatting contract.
///
/// TODO: implement. Suggested body:
///   std::ostringstream os;
///   os << q.value();
///   std::string text = os.str();
///   const std::string expr = detail::unit_expression(dimension_exponents<Dim>());
///   if (!expr.empty()) {
///       text += ' ';
///       text += expr;
///   }
///   return text;
/// Mark it `constexpr` only if you can do so cleanly; string formatting is
/// normally a runtime concern (R6 says "where it reasonably can").
// YOUR TASK: implement to_string.
//   1. Format q.value() with a default std::ostringstream (`os << q.value()`),
//      so 3.0 prints as "3" and 9.81 as "9.81".
//   2. If detail::unit_expression(dimension_exponents<Dim>()) is non-empty,
//      append ' ' followed by it; dimensionless quantities print just the
//      number. The exact canonical format is in the file comment above.
//   Tests: tests/test_io.cpp (including format -> parse round-trips).
template <class Dim, class Rep>
std::string to_string(const Quantity<Dim, Rep>& q) {
    (void)q;
    throw std::logic_error("TODO: implement quantity::to_string");
}

/// Stream a quantity in the same format as `to_string`.
template <class Dim, class Rep>
std::ostream& operator<<(std::ostream& os, const Quantity<Dim, Rep>& q) {
    return os << to_string(q);
}

}  // namespace quantity
