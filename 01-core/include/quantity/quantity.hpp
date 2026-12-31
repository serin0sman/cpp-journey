#pragma once

// The quantity type: a value plus a compile-time dimension.
//
// `Quantity<Dim, Rep>` stores its value in SI base units. The unit used to
// write the value (m, km, s, ...) is a construction/conversion convenience and
// is never stored: `1.0_km` and `1000.0_m` produce the same `Quantity<Length>`
// with `value() == 1000.0`. That is what makes valid code pay zero runtime
// cost — there is no runtime tag, table or scaling on the hot path.
//
// What is provided
// ----------------
//   * the class template, its storage, constructors and `value()`;
//   * the *signatures* of all operations, with return types computed by the
//     dimension algebra in `dimensions.hpp`.
//
// What is yours (each TODO below)
// --------------------------------
//   * `from<Unit>` / `in<Unit>`: scale by `Unit::ratio` and reject units whose
//     dimension does not match;
//   * arithmetic, scalar arithmetic, comparisons, compound assignment, `pow`;
//   * the compile-time compatibility checks and their diagnostics.
//
// Why the stubs are not `constexpr`
// ---------------------------------
// A `constexpr` function that unconditionally throws can never produce a
// constant expression, which is ill-formed (clang rejects it, gcc warns).
// Every stub below therefore throws without `constexpr`. Once you replace a
// stub with real arithmetic, mark it `constexpr` again where C++20 allows:
// `from`, `in`, the operators, `pow` and the literals in `units.hpp` should
// all be usable in constant expressions (see R6 and README "Definition of
// done"). The tests check runtime behaviour; the constexpr self-check is in
// `tests/test_quantity.cpp`.
//
// Diagnostics
// -----------
// The scaffold deliberately leaves the operators unconstrained, so
// `1.0_m + 2.0_s` currently *compiles*. The acceptance suite in
// `tests/compile_fail/` is the spec for what must be rejected and what the
// diagnostic must contain. Add a `static_assert` (suggested wording is in the
// TODOs; the expected substrings are in `tests/compile_fail/cases.json`) or a
// constrained overload before the runtime body.

#include <compare>
#include <concepts>
#include <stdexcept>
#include <string_view>
#include <type_traits>
#include <utility>

#include <quantity/dimensions.hpp>

namespace quantity {

/// A unit tag: a type carrying a base dimension, a `std::ratio` scale factor
/// and the symbol used by the parser. See `units.hpp` for the catalog.
template <class U>
concept UnitLike = requires {
    typename U::dimension;
    typename U::ratio;
    { U::symbol } -> std::convertible_to<std::string_view>;
};

/// A value of dimension `Dim`, stored in SI base units with representation
/// `Rep` (default `double`).
///
/// Client-facing contract:
///  - `Quantity<Dim, Rep>{}` is zero; `Quantity<Dim, Rep>{v}` is `v` in SI
///    base units (explicit).
///  - Copying and moving are the trivial operations of `Rep`; the type is
///    trivially copyable and standard-layout for standard-layout `Rep`.
///  - `value()` returns the SI value; `from<Unit>(v)` converts `v` from
///    `Unit` into SI; `in<Unit>()` expresses the SI value in `Unit`.
///  - Changing the representation is explicit, so narrowing is never
///    implicit. Only copy/move of identical `Quantity` types is implicit.
///  - `from`/`in` require a unit whose dimension equals `Dim`; anything else
///    must fail to compile.
template <class Dim, class Rep = double>
class Quantity {
public:
    using dimension = Dim;
    using rep = Rep;

    /// Zero-initialised quantity.
    constexpr Quantity() = default;

    /// Explicit value in SI base units, e.g. `Quantity<Length>{2.0}` == 2 m.
    constexpr explicit Quantity(Rep si_value) : value_(si_value) {}

    /// Explicit representation conversion between the same dimension, e.g.
    /// `Quantity<Length, int> whole{Quantity<Length>{2.9}}` == 2 m.
    /// Always explicit: implicit narrowing must not compile.
    template <class OtherRep>
        requires(std::convertible_to<OtherRep, Rep> && !std::is_same_v<OtherRep, Rep>)
    constexpr explicit Quantity(Quantity<Dim, OtherRep> other)
        : value_(static_cast<Rep>(other.value())) {}

    /// Construct a quantity from `value` expressed in `Unit`.
    ///
    /// Contract:
    ///  - `Quantity<Length>::from<Kilometer>(1.5)` has `value() == 1500.0`
    ///    (SI value = `value * Unit::ratio`).
    ///  - A `Unit` whose dimension is not exactly `Dim` must fail to compile.
    ///  - Mark `constexpr` once implemented.
    // YOUR TASK: implement from<Unit>.
    //   1. Add the dimension check from the TODO below so a unit of another
    //      dimension is rejected at compile time.
    //   2. Return Quantity{value * Unit::ratio::num / Unit::ratio::den},
    //      casting the ratio to Rep; multiply before dividing (100 cm -> 1 m
    //      stays exact). Inside the class, plain `Quantity` means this
    //      Quantity<Dim, Rep>; `Quantity<Dim>` would always be the double one.
    //   3. Mark the function `constexpr`.
    //   Tests: tests/test_units.cpp. No scaffold compile-fail case covers
    //   from<Unit> with a wrong unit — add one of your own (R8).
    template <class Unit>
        requires UnitLike<Unit>
    static Quantity from(Rep value) {
        // TODO: reject a unit with the wrong dimension before scaling:
        //   static_assert(std::is_same_v<typename Unit::dimension, Dim>,
        //       "quantity::Quantity::from<Unit>: unit dimension does not match "
        //       "this quantity's dimension");
        // TODO: return Quantity{value * Unit::ratio::num / Unit::ratio::den}
        // (cast the ratio to Rep; multiply before dividing so common values
        // such as 100 cm -> 1 m are exact).
        (void)value;
        throw std::logic_error("TODO: implement Quantity::from<Unit>");
    }

    /// Express this quantity in `Unit`.
    ///
    /// Contract:
    ///  - `(1.0_km).in<Meter>() == 1000.0`; `(100.0_cm).in<Meter>() == 1.0`.
    ///  - Round-trips: `from<U>(in<U>())` is within floating-point tolerance of
    ///    the original value for every unit U.
    ///  - A `Unit` whose dimension is not exactly `Dim` must fail to compile.
    ///  - Mark `constexpr` once implemented.
    // YOUR TASK: implement in<Unit>.
    //   1. Add the dimension check from the TODO below.
    //   2. Return value_ * Unit::ratio::den / Unit::ratio::num — the inverse
    //      scaling of from<Unit>.
    //   3. Mark the function `constexpr`.
    //   Tests: tests/test_units.cpp; compile_fail/conversion_to_wrong_unit.cpp.
    template <class Unit>
        requires UnitLike<Unit>
    Rep in() const {
        // TODO: reject a unit with the wrong dimension before scaling:
        //   static_assert(std::is_same_v<typename Unit::dimension, Dim>,
        //       "quantity::Quantity::in<Unit>: unit dimension does not match "
        //       "this quantity's dimension");
        // TODO: return value * Unit::ratio::den / Unit::ratio::num.
        throw std::logic_error("TODO: implement Quantity::in<Unit>");
    }

    /// The value in SI base units.
    constexpr Rep value() const noexcept { return value_; }

private:
    Rep value_{};
};

// ===========================================================================
// Arithmetic
// ===========================================================================
//
// All operators below are stubs: they declare the exact signature (including
// the composed return dimension) and throw. The compatibility checks are
// yours to add — see the TODO on each operator and tests/compile_fail/.

/// Same-dimension addition. `Quantity<Length>{2} + Quantity<Length>{3}` is
/// `Quantity<Length>{5}`. Mismatched dimensions must fail to compile.
// YOUR TASK: implement addition.
//   1. Add the same-dimension static_assert from the TODO below; the compiler
//      diagnostic must show both operand dimensions (cases.json expects
//      LengthExp<1> and TimeExp<1>).
//   2. Return Quantity<D1, R1>{lhs.value() + rhs.value()} and mark `constexpr`.
//   Tests: tests/test_quantity.cpp; compile_fail/add_length_and_time.cpp.
template <class D1, class D2, class R1, class R2>
    requires std::same_as<R1, R2>
auto operator+(Quantity<D1, R1> lhs, Quantity<D2, R2> rhs) -> Quantity<D1, R1> {
    // TODO: static_assert(std::is_same_v<D1, D2>,
    //     "quantity: cannot add or subtract quantities with different dimensions");
    (void)lhs;
    (void)rhs;
    throw std::logic_error("TODO: implement quantity addition");
}

/// Same-dimension subtraction (`lhs - rhs`). Mismatched dimensions must fail
/// to compile with the same "cannot add or subtract" diagnostic as `+`.
// YOUR TASK: implement subtraction.
//   1. Add the same-dimension static_assert from the TODO below.
//   2. Return Quantity<D1, R1>{lhs.value() - rhs.value()} and mark `constexpr`.
//   Tests: tests/test_quantity.cpp; same compile-fail requirement as `+`.
template <class D1, class D2, class R1, class R2>
    requires std::same_as<R1, R2>
auto operator-(Quantity<D1, R1> lhs, Quantity<D2, R2> rhs) -> Quantity<D1, R1> {
    // TODO: static_assert(std::is_same_v<D1, D2>,
    //     "quantity: cannot add or subtract quantities with different dimensions");
    (void)lhs;
    (void)rhs;
    throw std::logic_error("TODO: implement quantity subtraction");
}

/// Negation. `-Quantity<Length>{2}` is `Quantity<Length>{-2}`.
// YOUR TASK: implement unary negation.
//   Return Quantity<D, R>{-q.value()} and mark `constexpr`. No dimension check
//   is needed because the dimension does not change. Tests: test_quantity.cpp.
template <class D, class R>
auto operator-(Quantity<D, R> q) -> Quantity<D, R> {
    (void)q;
    throw std::logic_error("TODO: implement quantity negation");
}

/// Dimension-composing multiplication: `Length * Time` has dimension
/// `multiply_dimensions<Length, Time>`. Any two dimensions may be multiplied.
// YOUR TASK: implement quantity * quantity.
//   Return Quantity<multiply_dimensions<D1, D2>, R1>{lhs.value() * rhs.value()};
//   the composed return dimension is already in the signature. Mark `constexpr`.
//   Any two dimensions may be multiplied, so no static_assert is needed.
//   Tests: tests/test_quantity.cpp.
template <class D1, class D2, class R1, class R2>
    requires std::same_as<R1, R2>
auto operator*(Quantity<D1, R1> lhs, Quantity<D2, R2> rhs)
    -> Quantity<multiply_dimensions<D1, D2>, R1> {
    (void)lhs;
    (void)rhs;
    throw std::logic_error("TODO: implement quantity multiplication");
}

/// Dimension-composing division: `Length / Time` has dimension `Velocity`.
// YOUR TASK: implement quantity / quantity.
//   Return Quantity<divide_dimensions<D1, D2>, R1>{lhs.value() / rhs.value()};
//   the composed return dimension is already in the signature. Mark `constexpr`.
//   Any two dimensions may be divided, so no static_assert is needed.
//   Tests: tests/test_quantity.cpp.
template <class D1, class D2, class R1, class R2>
    requires std::same_as<R1, R2>
auto operator/(Quantity<D1, R1> lhs, Quantity<D2, R2> rhs)
    -> Quantity<divide_dimensions<D1, D2>, R1> {
    (void)lhs;
    (void)rhs;
    throw std::logic_error("TODO: implement quantity division");
}

/// Scale a quantity by a scalar, keeping its dimension: `2.0 * 3.0_m`.
// YOUR TASK: implement quantity * scalar.
//   Return Quantity<D, R>{q.value() * static_cast<R>(scalar)} and mark
//   `constexpr`; the dimension is unchanged. Tests: tests/test_quantity.cpp.
template <class D, class R, class S>
    requires std::convertible_to<S, R>
auto operator*(Quantity<D, R> q, S scalar) -> Quantity<D, R> {
    (void)q;
    (void)scalar;
    throw std::logic_error("TODO: implement quantity * scalar");
}

/// Scale a quantity by a scalar: `3.0_m * 2.0`.
// YOUR TASK: implement scalar * quantity.
//   Return Quantity<D, R>{static_cast<R>(scalar) * q.value()} and mark
//   `constexpr`; same result as the other scalar multiply.
//   Tests: tests/test_quantity.cpp.
template <class D, class R, class S>
    requires std::convertible_to<S, R>
auto operator*(S scalar, Quantity<D, R> q) -> Quantity<D, R> {
    (void)scalar;
    (void)q;
    throw std::logic_error("TODO: implement scalar * quantity");
}

/// Divide a quantity by a scalar, keeping its dimension: `6.0_m / 2.0`.
// YOUR TASK: implement quantity / scalar.
//   Return Quantity<D, R>{q.value() / static_cast<R>(scalar)} and mark
//   `constexpr`; the dimension is unchanged. Tests: tests/test_quantity.cpp.
template <class D, class R, class S>
    requires std::convertible_to<S, R>
auto operator/(Quantity<D, R> q, S scalar) -> Quantity<D, R> {
    (void)q;
    (void)scalar;
    throw std::logic_error("TODO: implement quantity / scalar");
}

/// Divide a scalar by a quantity, inverting the dimension:
/// `1.0 / 2.0_s` has dimension `Frequency`.
// YOUR TASK: implement scalar / quantity.
//   Return Quantity<inverse_dimension<D>, R>{static_cast<R>(scalar) / q.value()};
//   the inverted return dimension is already in the signature. Mark `constexpr`.
//   Tests: tests/test_quantity.cpp.
template <class D, class R, class S>
    requires std::convertible_to<S, R>
auto operator/(S scalar, Quantity<D, R> q) -> Quantity<inverse_dimension<D>, R> {
    (void)scalar;
    (void)q;
    throw std::logic_error("TODO: implement scalar / quantity");
}

/// Same-dimension `+=`. Mismatched dimensions must fail to compile.
// YOUR TASK: implement +=.
//   1. Add the same-dimension static_assert from the TODO below.
//   2. Update lhs, e.g. lhs = Quantity<D1, R1>{lhs.value() + rhs.value()},
//      and return lhs. Mark `constexpr`.
//   Tests: tests/test_quantity.cpp; compile-fail/add_length_and_time.cpp
//   (same-dimension rule as `+`).
template <class D1, class D2, class R1, class R2>
    requires std::same_as<R1, R2>
auto operator+=(Quantity<D1, R1>& lhs, Quantity<D2, R2> rhs) -> Quantity<D1, R1>& {
    // TODO: static_assert(std::is_same_v<D1, D2>,
    //     "quantity: cannot add or subtract quantities with different dimensions");
    (void)lhs;
    (void)rhs;
    throw std::logic_error("TODO: implement quantity +=");
}

/// Same-dimension `-=`. Mismatched dimensions must fail to compile.
// YOUR TASK: implement -=.
//   1. Add the same-dimension static_assert from the TODO below.
//   2. Update lhs, e.g. lhs = Quantity<D1, R1>{lhs.value() - rhs.value()},
//      and return lhs. Mark `constexpr`.
//   Tests: tests/test_quantity.cpp; same compile-fail rule as `-`.
template <class D1, class D2, class R1, class R2>
    requires std::same_as<R1, R2>
auto operator-=(Quantity<D1, R1>& lhs, Quantity<D2, R2> rhs) -> Quantity<D1, R1>& {
    // TODO: static_assert(std::is_same_v<D1, D2>,
    //     "quantity: cannot add or subtract quantities with different dimensions");
    (void)lhs;
    (void)rhs;
    throw std::logic_error("TODO: implement quantity -=");
}

/// Integer power: `pow<2>(3.0_m)` is an `Area` of 9 m^2, `pow<-1>(2.0_s)` is a
/// `Frequency` of 0.5 Hz, `pow<0>(q)` is a dimensionless 1. Negative and zero
/// exponents are allowed; fractional powers are out of scope by design.
// YOUR TASK: implement pow<N>.
//   Compute q.value()^N: multiply N times for N > 0, return R{1} for N == 0,
//   and return R{1} / value^(-N) for N < 0. The return dimension
//   dimension_power<D, N> is already in the signature. Keep it `constexpr`
//   (use a loop, not std::pow). Tests: tests/test_quantity.cpp.
template <int N, class D, class R>
auto pow(Quantity<D, R> q) -> Quantity<dimension_power<D, N>, R> {
    (void)q;
    throw std::logic_error("TODO: implement quantity::pow<N>");
}

// ===========================================================================
// Comparisons
// ===========================================================================
//
// `operator==` supplies `==` and (via C++20's rewrite rule) `!=`.
// `operator<=>` supplies `<`, `<=`, `>`, `>=`. Same dimension only; the
// static_asserts below are the messages. `std::partial_ordering` is the right
// category for floating-point representations.

/// Equality of same-dimension quantities. Exact comparison of the stored SI
/// values (use a tolerance in tests when a value came through a non-binary
/// ratio). Mismatched dimensions must fail to compile with a "cannot compare"
/// diagnostic.
// YOUR TASK: implement equality.
//   1. Add the same-dimension static_assert from the TODO below.
//   2. Return lhs.value() == rhs.value() and mark `constexpr`.
//   `!=` comes for free from C++20's rewritten candidates.
//   Tests: tests/test_quantity.cpp; compile_fail/compare_length_and_time.cpp
//   is the ordering analogue (same "cannot compare" rule).
template <class D1, class D2, class R1, class R2>
    requires std::same_as<R1, R2>
auto operator==(Quantity<D1, R1> lhs, Quantity<D2, R2> rhs) -> bool {
    // TODO: static_assert(std::is_same_v<D1, D2>,
    //     "quantity: cannot compare quantities with different dimensions");
    (void)lhs;
    (void)rhs;
    throw std::logic_error("TODO: implement quantity equality");
}

/// Three-way comparison of same-dimension quantities. Mismatched dimensions
/// must fail to compile with a "cannot compare" diagnostic.
// YOUR TASK: implement three-way comparison.
//   1. Add the same-dimension static_assert from the TODO below; the compiler
//      diagnostic must show both operand dimensions (cases.json expects
//      LengthExp<1> and TimeExp<1>).
//   2. Return lhs.value() <=> rhs.value() and mark `constexpr`.
//   `<`, `<=`, `>`, `>=` are generated from this operator.
//   Tests: tests/test_quantity.cpp; compile_fail/compare_length_and_time.cpp.
template <class D1, class D2, class R1, class R2>
    requires std::same_as<R1, R2>
auto operator<=>(Quantity<D1, R1> lhs, Quantity<D2, R2> rhs) -> std::partial_ordering {
    // TODO: static_assert(std::is_same_v<D1, D2>,
    //     "quantity: cannot compare quantities with different dimensions");
    (void)lhs;
    (void)rhs;
    throw std::logic_error("TODO: implement quantity comparison");
}

}  // namespace quantity
