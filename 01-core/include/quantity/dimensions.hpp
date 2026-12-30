#pragma once

// Dimension algebra for the `quantity` capstone.
//
// A dimension (length, force, ...) is a product of integer powers of the seven
// SI base dimensions. This file is the *provided* type-level machinery: it has
// no runtime cost, no `.cpp`, and nothing for you to implement. Read it, use
// it, and extend the alias list at the bottom if you add derived dimensions.
//
// Representation
// --------------
// `Dimensions<L, M, T, I, Th, N, J>` carries one integer exponent per base
// dimension:
//
//   L  length (m)           M  mass (kg)         T  time (s)
//   I  electric current (A) Th temperature (K)   N  amount of substance (mol)
//   J  luminous intensity (cd)
//
// Each exponent is a tiny wrapper type (`LengthExp<1>`, `TimeExp<-1>`, ...)
// rather than a bare `int`. The wrapper names show up in compiler diagnostics,
// which is what lets a rejected `1.0_m + 2.0_s` mention `LengthExp<1>` and
// `TimeExp<1>` instead of an anonymous list of numbers. Always build
// dimensions through the aliases and helpers below so the canonical form is
// preserved (equality is `std::is_same_v`).
//
// Scope: integer exponents only, including negative and zero. There is no
// fractional power and no runtime dimension.

#include <array>
#include <string_view>
#include <type_traits>

namespace quantity {

// ---------------------------------------------------------------------------
// Exponent tags (one family per SI base dimension)
// ---------------------------------------------------------------------------

template <int E>
struct LengthExp {
    static constexpr int value = E;
};
template <int E>
struct MassExp {
    static constexpr int value = E;
};
template <int E>
struct TimeExp {
    static constexpr int value = E;
};
template <int E>
struct CurrentExp {
    static constexpr int value = E;
};
template <int E>
struct TemperatureExp {
    static constexpr int value = E;
};
template <int E>
struct AmountExp {
    static constexpr int value = E;
};
template <int E>
struct LuminousExp {
    static constexpr int value = E;
};

// ---------------------------------------------------------------------------
// A dimension: one exponent per base dimension
// ---------------------------------------------------------------------------

template <class L, class M, class T, class I, class Th, class N, class J>
struct Dimensions {
    static constexpr int length = L::value;
    static constexpr int mass = M::value;
    static constexpr int time = T::value;
    static constexpr int current = I::value;
    static constexpr int temperature = Th::value;
    static constexpr int amount = N::value;
    static constexpr int luminous = J::value;

    static constexpr bool is_dimensionless =
        (length == 0 && mass == 0 && time == 0 && current == 0 && temperature == 0 &&
         amount == 0 && luminous == 0);
};

// ---------------------------------------------------------------------------
// Composition: multiply, divide and integer power
// ---------------------------------------------------------------------------

namespace detail {

template <class A, class B>
struct DimensionProduct;

template <class L1, class M1, class T1, class I1, class Th1, class N1, class J1, class L2,
          class M2, class T2, class I2, class Th2, class N2, class J2>
struct DimensionProduct<Dimensions<L1, M1, T1, I1, Th1, N1, J1>,
                        Dimensions<L2, M2, T2, I2, Th2, N2, J2>> {
    using type = Dimensions<LengthExp<L1::value + L2::value>,
                            MassExp<M1::value + M2::value>,
                            TimeExp<T1::value + T2::value>,
                            CurrentExp<I1::value + I2::value>,
                            TemperatureExp<Th1::value + Th2::value>,
                            AmountExp<N1::value + N2::value>,
                            LuminousExp<J1::value + J2::value>>;
};

template <class A, class B>
struct DimensionQuotient;

template <class L1, class M1, class T1, class I1, class Th1, class N1, class J1, class L2,
          class M2, class T2, class I2, class Th2, class N2, class J2>
struct DimensionQuotient<Dimensions<L1, M1, T1, I1, Th1, N1, J1>,
                         Dimensions<L2, M2, T2, I2, Th2, N2, J2>> {
    using type = Dimensions<LengthExp<L1::value - L2::value>,
                            MassExp<M1::value - M2::value>,
                            TimeExp<T1::value - T2::value>,
                            CurrentExp<I1::value - I2::value>,
                            TemperatureExp<Th1::value - Th2::value>,
                            AmountExp<N1::value - N2::value>,
                            LuminousExp<J1::value - J2::value>>;
};

template <class D, int N>
struct DimensionPower;

template <class L, class M, class T, class I, class Th, class A, class J, int N>
struct DimensionPower<Dimensions<L, M, T, I, Th, A, J>, N> {
    using type = Dimensions<LengthExp<L::value * N>,
                            MassExp<M::value * N>,
                            TimeExp<T::value * N>,
                            CurrentExp<I::value * N>,
                            TemperatureExp<Th::value * N>,
                            AmountExp<A::value * N>,
                            LuminousExp<J::value * N>>;
};

}  // namespace detail

/// The dimension of `A * B` (exponents add).
template <class A, class B>
using multiply_dimensions = typename detail::DimensionProduct<A, B>::type;

/// The dimension of `A / B` (exponents subtract).
template <class A, class B>
using divide_dimensions = typename detail::DimensionQuotient<A, B>::type;

/// The dimension of `A^N`, for any integer N (negative and zero included).
template <class A, int N>
using dimension_power = typename detail::DimensionPower<A, N>::type;

// ---------------------------------------------------------------------------
// Base dimensions
// ---------------------------------------------------------------------------

using Dimensionless =
    Dimensions<LengthExp<0>, MassExp<0>, TimeExp<0>, CurrentExp<0>, TemperatureExp<0>,
               AmountExp<0>, LuminousExp<0>>;

using Length = Dimensions<LengthExp<1>, MassExp<0>, TimeExp<0>, CurrentExp<0>,
                          TemperatureExp<0>, AmountExp<0>, LuminousExp<0>>;
using Mass = Dimensions<LengthExp<0>, MassExp<1>, TimeExp<0>, CurrentExp<0>,
                        TemperatureExp<0>, AmountExp<0>, LuminousExp<0>>;
using Time = Dimensions<LengthExp<0>, MassExp<0>, TimeExp<1>, CurrentExp<0>,
                        TemperatureExp<0>, AmountExp<0>, LuminousExp<0>>;
using Current =
    Dimensions<LengthExp<0>, MassExp<0>, TimeExp<0>, CurrentExp<1>, TemperatureExp<0>,
               AmountExp<0>, LuminousExp<0>>;
using Temperature =
    Dimensions<LengthExp<0>, MassExp<0>, TimeExp<0>, CurrentExp<0>, TemperatureExp<1>,
               AmountExp<0>, LuminousExp<0>>;
using Amount = Dimensions<LengthExp<0>, MassExp<0>, TimeExp<0>, CurrentExp<0>,
                          TemperatureExp<0>, AmountExp<1>, LuminousExp<0>>;
using LuminousIntensity = Dimensions<LengthExp<0>, MassExp<0>, TimeExp<0>, CurrentExp<0>,
                                     TemperatureExp<0>, AmountExp<0>, LuminousExp<1>>;

/// The dimension of `1 / A` (e.g. `inverse_dimension<Time>` is `Frequency`).
template <class A>
using inverse_dimension = divide_dimensions<Dimensionless, A>;

// ---------------------------------------------------------------------------
// Derived dimensions (the starter catalog — add more if your physics needs it)
// ---------------------------------------------------------------------------

using Area = multiply_dimensions<Length, Length>;
using Volume = multiply_dimensions<Area, Length>;
using Velocity = divide_dimensions<Length, Time>;
using Acceleration = divide_dimensions<Velocity, Time>;
using Frequency = divide_dimensions<Dimensionless, Time>;
using Momentum = multiply_dimensions<Mass, Velocity>;
using Force = multiply_dimensions<Mass, Acceleration>;
using Energy = multiply_dimensions<Force, Length>;
using Power = divide_dimensions<Energy, Time>;
using Pressure = divide_dimensions<Force, Area>;
using Density = divide_dimensions<Mass, Volume>;
using Charge = multiply_dimensions<Current, Time>;
using Voltage = divide_dimensions<Power, Current>;
using Resistance = divide_dimensions<Voltage, Current>;

// ---------------------------------------------------------------------------
// Helpers used by the parser, formatter and tests
// ---------------------------------------------------------------------------

/// The exponent array of a dimension, in the order {L, M, T, I, Th, N, J}.
template <class Dim>
constexpr std::array<int, 7> dimension_exponents() {
    return {Dim::length, Dim::mass, Dim::time, Dim::current,
            Dim::temperature, Dim::amount, Dim::luminous};
}

/// Human-readable name for the known dimensions. Used in parser diagnostics
/// and tests. Unknown/composed dimensions report "unknown dimension"; add a
/// specialization below if you introduce a named dimension you want to show.
namespace detail {

template <class Dim>
struct DimensionName {
    static constexpr std::string_view value = "unknown dimension";
};

template <>
struct DimensionName<Dimensionless> {
    static constexpr std::string_view value = "dimensionless";
};
template <>
struct DimensionName<Length> {
    static constexpr std::string_view value = "Length";
};
template <>
struct DimensionName<Mass> {
    static constexpr std::string_view value = "Mass";
};
template <>
struct DimensionName<Time> {
    static constexpr std::string_view value = "Time";
};
template <>
struct DimensionName<Current> {
    static constexpr std::string_view value = "Current";
};
template <>
struct DimensionName<Temperature> {
    static constexpr std::string_view value = "Temperature";
};
template <>
struct DimensionName<Amount> {
    static constexpr std::string_view value = "Amount";
};
template <>
struct DimensionName<LuminousIntensity> {
    static constexpr std::string_view value = "LuminousIntensity";
};
template <>
struct DimensionName<Area> {
    static constexpr std::string_view value = "Area";
};
template <>
struct DimensionName<Volume> {
    static constexpr std::string_view value = "Volume";
};
template <>
struct DimensionName<Velocity> {
    static constexpr std::string_view value = "Velocity";
};
template <>
struct DimensionName<Acceleration> {
    static constexpr std::string_view value = "Acceleration";
};
template <>
struct DimensionName<Frequency> {
    static constexpr std::string_view value = "Frequency";
};
template <>
struct DimensionName<Momentum> {
    static constexpr std::string_view value = "Momentum";
};
template <>
struct DimensionName<Force> {
    static constexpr std::string_view value = "Force";
};
template <>
struct DimensionName<Energy> {
    static constexpr std::string_view value = "Energy";
};
template <>
struct DimensionName<Power> {
    static constexpr std::string_view value = "Power";
};
template <>
struct DimensionName<Pressure> {
    static constexpr std::string_view value = "Pressure";
};
template <>
struct DimensionName<Density> {
    static constexpr std::string_view value = "Density";
};
template <>
struct DimensionName<Charge> {
    static constexpr std::string_view value = "Charge";
};
template <>
struct DimensionName<Voltage> {
    static constexpr std::string_view value = "Voltage";
};
template <>
struct DimensionName<Resistance> {
    static constexpr std::string_view value = "Resistance";
};

}  // namespace detail

template <class Dim>
constexpr std::string_view dimension_name() {
    return detail::DimensionName<Dim>::value;
}

// ---------------------------------------------------------------------------
// Compile-time sanity checks (these run in every translation unit that
// includes this header; they document the algebra and catch regressions).
// ---------------------------------------------------------------------------

static_assert(std::is_same_v<multiply_dimensions<Length, Time>,
                             multiply_dimensions<Time, Length>>,
              "dimension multiplication must be commutative");
static_assert(std::is_same_v<divide_dimensions<multiply_dimensions<Length, Time>, Time>,
                             Length>,
              "division must invert multiplication");
static_assert(std::is_same_v<multiply_dimensions<Length, inverse_dimension<Length>>,
                             Dimensionless>,
              "a dimension times its inverse must be dimensionless");
static_assert(std::is_same_v<dimension_power<Time, -1>, Frequency>);
static_assert(std::is_same_v<dimension_power<Length, 0>, Dimensionless>);
static_assert(std::is_same_v<multiply_dimensions<Force, Length>, Energy>);
static_assert(std::is_same_v<dimension_power<Velocity, 2>, divide_dimensions<Energy, Mass>>);
static_assert(Length::length == 1 && Length::mass == 0 && Length::time == 0);
static_assert(Dimensionless::is_dimensionless && !Length::is_dimensionless);
static_assert(dimension_exponents<Velocity>() == std::array<int, 7>{1, 0, -1, 0, 0, 0, 0});
static_assert(dimension_name<Velocity>() == "Velocity");

}  // namespace quantity
