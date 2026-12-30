#pragma once

// Unit catalog and user-defined literals.
//
// What is provided
// ----------------
//   * ~24 unit tags. Each names its dimension, its `std::ratio` relative to the
//     SI base unit, and its parser symbol.
//   * `unit_info<U>()` and `kUnitCatalog`: the same data in runtime form, for
//     the parser and diagnostics. Extend the catalog if you add a unit.
//
// What is yours
// -------------
//   * Every literal in `namespace literals` is a TODO stub. Each one is a
//     one-liner once `Quantity::from<Unit>` works:
//         return Quantity<Length>::from<Meter>(static_cast<double>(value));
//     The tests in tests/test_units.cpp convert every literal back to its SI
//     base unit, so they are the exact spec.
//
// Scale factors are `std::ratio` values, so they are exact integers, not
// floating-point constants. Conversion arithmetic is the student's job in
// Quantity::from / Quantity::in; the tests require round-trips within
// floating-point tolerance.
//
// Non-SI time units (minute, hour, day, Julian year) are included because the
// Hubble-time example reads better with them. The starter catalog has 24
// units and 14 derived dimensions (see dimensions.hpp); "about 20" is the
// floor, not a cap — add what your physics needs.

#include <array>
#include <cstdint>
#include <ratio>
#include <stdexcept>
#include <string_view>

#include <quantity/quantity.hpp>

namespace quantity {

// ---------------------------------------------------------------------------
// Length
// ---------------------------------------------------------------------------

struct Meter {
    using dimension = Length;
    using ratio = std::ratio<1>;
    static constexpr std::string_view symbol = "m";
};
struct Kilometer {
    using dimension = Length;
    using ratio = std::ratio<1000>;
    static constexpr std::string_view symbol = "km";
};
struct Centimeter {
    using dimension = Length;
    using ratio = std::ratio<1, 100>;
    static constexpr std::string_view symbol = "cm";
};
struct Millimeter {
    using dimension = Length;
    using ratio = std::ratio<1, 1000>;
    static constexpr std::string_view symbol = "mm";
};

// ---------------------------------------------------------------------------
// Mass
// ---------------------------------------------------------------------------

struct Kilogram {
    using dimension = Mass;
    using ratio = std::ratio<1>;
    static constexpr std::string_view symbol = "kg";
};
struct Gram {
    using dimension = Mass;
    using ratio = std::ratio<1, 1000>;
    static constexpr std::string_view symbol = "g";
};

// ---------------------------------------------------------------------------
// Time
// ---------------------------------------------------------------------------

struct Second {
    using dimension = Time;
    using ratio = std::ratio<1>;
    static constexpr std::string_view symbol = "s";
};
struct Millisecond {
    using dimension = Time;
    using ratio = std::ratio<1, 1000>;
    static constexpr std::string_view symbol = "ms";
};
struct Minute {
    using dimension = Time;
    using ratio = std::ratio<60>;
    static constexpr std::string_view symbol = "min";
};
struct Hour {
    using dimension = Time;
    using ratio = std::ratio<3600>;
    static constexpr std::string_view symbol = "h";
};
struct Day {
    using dimension = Time;
    using ratio = std::ratio<86400>;
    static constexpr std::string_view symbol = "d";
};
/// Julian year (365.25 days), a common astronomy convenience unit.
struct Year {
    using dimension = Time;
    using ratio = std::ratio<31557600>;
    static constexpr std::string_view symbol = "yr";
};

// ---------------------------------------------------------------------------
// Remaining SI base units
// ---------------------------------------------------------------------------

struct Ampere {
    using dimension = Current;
    using ratio = std::ratio<1>;
    static constexpr std::string_view symbol = "A";
};
struct Kelvin {
    using dimension = Temperature;
    using ratio = std::ratio<1>;
    static constexpr std::string_view symbol = "K";
};
struct Mole {
    using dimension = Amount;
    using ratio = std::ratio<1>;
    static constexpr std::string_view symbol = "mol";
};
struct Candela {
    using dimension = LuminousIntensity;
    using ratio = std::ratio<1>;
    static constexpr std::string_view symbol = "cd";
};

// ---------------------------------------------------------------------------
// Named SI derived units (all ratio 1: the dimension carries the composition)
// ---------------------------------------------------------------------------

struct Newton {
    using dimension = Force;
    using ratio = std::ratio<1>;
    static constexpr std::string_view symbol = "N";
};
struct Joule {
    using dimension = Energy;
    using ratio = std::ratio<1>;
    static constexpr std::string_view symbol = "J";
};
struct Watt {
    using dimension = Power;
    using ratio = std::ratio<1>;
    static constexpr std::string_view symbol = "W";
};
struct Pascal {
    using dimension = Pressure;
    using ratio = std::ratio<1>;
    static constexpr std::string_view symbol = "Pa";
};
struct Hertz {
    using dimension = Frequency;
    using ratio = std::ratio<1>;
    static constexpr std::string_view symbol = "Hz";
};
struct Coulomb {
    using dimension = Charge;
    using ratio = std::ratio<1>;
    static constexpr std::string_view symbol = "C";
};
struct Volt {
    using dimension = Voltage;
    using ratio = std::ratio<1>;
    static constexpr std::string_view symbol = "V";
};
struct Ohm {
    using dimension = Resistance;
    using ratio = std::ratio<1>;
    static constexpr std::string_view symbol = "ohm";
};

// ---------------------------------------------------------------------------
// Runtime view of a unit (parser table and diagnostics)
// ---------------------------------------------------------------------------

/// Everything the parser needs to know about one unit, without carrying the
/// type. `exponents` is in the `dimension_exponents()` order {L, M, T, I, Th, N, J}.
struct UnitInfo {
    std::string_view symbol;
    std::array<int, 7> exponents;
    std::intmax_t num;
    std::intmax_t den;
};

template <UnitLike U>
constexpr UnitInfo unit_info() {
    return UnitInfo{
        U::symbol,
        {U::dimension::length, U::dimension::mass, U::dimension::time, U::dimension::current,
         U::dimension::temperature, U::dimension::amount, U::dimension::luminous},
        U::ratio::num,
        U::ratio::den,
    };
}

/// Every unit the parser accepts. Add a unit here (and its literal) when you
/// extend the catalog; keep symbols unique.
inline constexpr std::array<UnitInfo, 24> kUnitCatalog = {
    unit_info<Meter>(),     unit_info<Kilometer>(), unit_info<Centimeter>(),
    unit_info<Millimeter>(), unit_info<Kilogram>(), unit_info<Gram>(),
    unit_info<Second>(),    unit_info<Millisecond>(), unit_info<Minute>(),
    unit_info<Hour>(),      unit_info<Day>(),       unit_info<Year>(),
    unit_info<Ampere>(),    unit_info<Kelvin>(),    unit_info<Mole>(),
    unit_info<Candela>(),   unit_info<Newton>(),    unit_info<Joule>(),
    unit_info<Watt>(),      unit_info<Pascal>(),    unit_info<Hertz>(),
    unit_info<Coulomb>(),   unit_info<Volt>(),      unit_info<Ohm>(),
};

static_assert(kUnitCatalog.size() >= 20, "the starter catalog should cover about 20 SI units");
static_assert(std::is_same_v<Newton::dimension, Force>);
static_assert(std::is_same_v<Hertz::dimension, Frequency>);
static_assert(Kilometer::ratio::num == 1000 && Kilometer::ratio::den == 1);
static_assert(Centimeter::ratio::num == 1 && Centimeter::ratio::den == 100);
static_assert(Gram::ratio::num == 1 && Gram::ratio::den == 1000);
static_assert(Year::ratio::num == 31557600);

// ---------------------------------------------------------------------------
// User-defined literals
// ---------------------------------------------------------------------------
//
// A literal returns the quantity expressed in SI base units:
//
//     1.0_km  ==  Quantity<Length>::from<Kilometer>(1.0)  ==  1000 m
//     2.5_cm  ==  Quantity<Length>::from<Centimeter>(2.5)
//     1.0_N   ==  Quantity<Force>::from<Newton>(1.0)
//
// TODO: implement every literal below. Replace the throw with
//     return Quantity<Dim>::from<Unit>(static_cast<double>(value));
// (kept non-constexpr for now because `from` is a TODO stub; mark them
// `constexpr` once that works — see R6).
//
// Integer literals such as `1_m` are not provided: write `1.0_m`.
//
// Binding note: a user-defined literal binds tightly to the numeric token, so
// write `(1.0_m).in<Meter>()`, not `1.0_m.in<Meter>()` — the latter is lexed
// as one numeric literal with the suffix `_m.in` and fails to compile.

namespace literals {

inline Quantity<Length> operator""_m(long double value) {
    (void)value;
    throw std::logic_error("TODO: implement quantity::literals::operator\"\"_m");
}
inline Quantity<Length> operator""_km(long double value) {
    (void)value;
    throw std::logic_error("TODO: implement quantity::literals::operator\"\"_km");
}
inline Quantity<Length> operator""_cm(long double value) {
    (void)value;
    throw std::logic_error("TODO: implement quantity::literals::operator\"\"_cm");
}
inline Quantity<Length> operator""_mm(long double value) {
    (void)value;
    throw std::logic_error("TODO: implement quantity::literals::operator\"\"_mm");
}

inline Quantity<Mass> operator""_kg(long double value) {
    (void)value;
    throw std::logic_error("TODO: implement quantity::literals::operator\"\"_kg");
}
inline Quantity<Mass> operator""_g(long double value) {
    (void)value;
    throw std::logic_error("TODO: implement quantity::literals::operator\"\"_g");
}

inline Quantity<Time> operator""_s(long double value) {
    (void)value;
    throw std::logic_error("TODO: implement quantity::literals::operator\"\"_s");
}
inline Quantity<Time> operator""_ms(long double value) {
    (void)value;
    throw std::logic_error("TODO: implement quantity::literals::operator\"\"_ms");
}
inline Quantity<Time> operator""_min(long double value) {
    (void)value;
    throw std::logic_error("TODO: implement quantity::literals::operator\"\"_min");
}
inline Quantity<Time> operator""_h(long double value) {
    (void)value;
    throw std::logic_error("TODO: implement quantity::literals::operator\"\"_h");
}
inline Quantity<Time> operator""_d(long double value) {
    (void)value;
    throw std::logic_error("TODO: implement quantity::literals::operator\"\"_d");
}
inline Quantity<Time> operator""_yr(long double value) {
    (void)value;
    throw std::logic_error("TODO: implement quantity::literals::operator\"\"_yr");
}

inline Quantity<Current> operator""_A(long double value) {
    (void)value;
    throw std::logic_error("TODO: implement quantity::literals::operator\"\"_A");
}
inline Quantity<Temperature> operator""_K(long double value) {
    (void)value;
    throw std::logic_error("TODO: implement quantity::literals::operator\"\"_K");
}
inline Quantity<Amount> operator""_mol(long double value) {
    (void)value;
    throw std::logic_error("TODO: implement quantity::literals::operator\"\"_mol");
}
inline Quantity<LuminousIntensity> operator""_cd(long double value) {
    (void)value;
    throw std::logic_error("TODO: implement quantity::literals::operator\"\"_cd");
}

inline Quantity<Force> operator""_N(long double value) {
    (void)value;
    throw std::logic_error("TODO: implement quantity::literals::operator\"\"_N");
}
inline Quantity<Energy> operator""_J(long double value) {
    (void)value;
    throw std::logic_error("TODO: implement quantity::literals::operator\"\"_J");
}
inline Quantity<Power> operator""_W(long double value) {
    (void)value;
    throw std::logic_error("TODO: implement quantity::literals::operator\"\"_W");
}
inline Quantity<Pressure> operator""_Pa(long double value) {
    (void)value;
    throw std::logic_error("TODO: implement quantity::literals::operator\"\"_Pa");
}
inline Quantity<Frequency> operator""_Hz(long double value) {
    (void)value;
    throw std::logic_error("TODO: implement quantity::literals::operator\"\"_Hz");
}
inline Quantity<Charge> operator""_C(long double value) {
    (void)value;
    throw std::logic_error("TODO: implement quantity::literals::operator\"\"_C");
}
inline Quantity<Voltage> operator""_V(long double value) {
    (void)value;
    throw std::logic_error("TODO: implement quantity::literals::operator\"\"_V");
}
inline Quantity<Resistance> operator""_ohm(long double value) {
    (void)value;
    throw std::logic_error("TODO: implement quantity::literals::operator\"\"_ohm");
}

}  // namespace literals

}  // namespace quantity
