// Compile-time tests for the provided dimension algebra (dimensions.hpp).
//
// Every check here is a static_assert: passing compilation is the test. The
// single TEST_CASE exists so CTest reports that the compile-time checks ran.

#include <quantity/dimensions.hpp>

#include <array>
#include <type_traits>

#include <catch2/catch_test_macros.hpp>

using namespace quantity;

namespace {

// Multiplication adds exponents, and the canonical form is commutative.
static_assert(std::is_same_v<multiply_dimensions<Length, Time>,
                             multiply_dimensions<Time, Length>>);
static_assert(std::is_same_v<multiply_dimensions<Length, Length>, Area>);
static_assert(std::is_same_v<multiply_dimensions<Area, Length>, Volume>);
static_assert(std::is_same_v<multiply_dimensions<Mass, Acceleration>, Force>);
static_assert(std::is_same_v<multiply_dimensions<Force, Length>, Energy>);
static_assert(std::is_same_v<multiply_dimensions<Mass, Velocity>, Momentum>);
static_assert(std::is_same_v<multiply_dimensions<Current, Time>, Charge>);
static_assert(std::is_same_v<multiply_dimensions<Velocity, Time>, Length>);

// Division subtracts exponents.
static_assert(std::is_same_v<divide_dimensions<Length, Time>, Velocity>);
static_assert(std::is_same_v<divide_dimensions<Velocity, Time>, Acceleration>);
static_assert(std::is_same_v<divide_dimensions<Energy, Time>, Power>);
static_assert(std::is_same_v<divide_dimensions<Force, Area>, Pressure>);
static_assert(std::is_same_v<divide_dimensions<Mass, Volume>, Density>);
static_assert(std::is_same_v<divide_dimensions<Power, Current>, Voltage>);
static_assert(std::is_same_v<divide_dimensions<Voltage, Current>, Resistance>);
static_assert(std::is_same_v<divide_dimensions<Dimensionless, Time>, Frequency>);
static_assert(std::is_same_v<divide_dimensions<Length, Length>, Dimensionless>);
static_assert(std::is_same_v<inverse_dimension<Time>, Frequency>);

// Integer powers: positive, zero and negative.
static_assert(std::is_same_v<dimension_power<Length, 2>, Area>);
static_assert(std::is_same_v<dimension_power<Length, 3>, Volume>);
static_assert(std::is_same_v<dimension_power<Time, -1>, Frequency>);
static_assert(std::is_same_v<dimension_power<Velocity, 2>, divide_dimensions<Energy, Mass>>);
static_assert(std::is_same_v<dimension_power<Length, 0>, Dimensionless>);
static_assert(std::is_same_v<dimension_power<Dimensionless, 5>, Dimensionless>);
static_assert(std::is_same_v<
              multiply_dimensions<dimension_power<Length, 2>, inverse_dimension<Time>>,
              divide_dimensions<Area, Time>>);

// Base-dimension exponents.
static_assert(Length::length == 1 && Length::mass == 0 && Length::time == 0 &&
              Length::current == 0 && Length::temperature == 0 && Length::amount == 0 &&
              Length::luminous == 0);
static_assert(Mass::mass == 1);
static_assert(Time::time == 1);
static_assert(Current::current == 1);
static_assert(Temperature::temperature == 1);
static_assert(Amount::amount == 1);
static_assert(LuminousIntensity::luminous == 1);
static_assert(Force::mass == 1 && Force::length == 1 && Force::time == -2);
static_assert(Velocity::length == 1 && Velocity::time == -1);
static_assert(Dimensionless::is_dimensionless && !Length::is_dimensionless);

// Helpers used by the parser/formatter and tests.
static_assert(dimension_exponents<Velocity>() == std::array<int, 7>{1, 0, -1, 0, 0, 0, 0});
static_assert(dimension_exponents<Force>() == std::array<int, 7>{1, 1, -2, 0, 0, 0, 0});
static_assert(dimension_exponents<Dimensionless>() == std::array<int, 7>{0, 0, 0, 0, 0, 0, 0});
static_assert(dimension_name<Velocity>() == "Velocity");
static_assert(dimension_name<Force>() == "Force");
static_assert(dimension_name<Dimensionless>() == "dimensionless");
static_assert(dimension_name<multiply_dimensions<Length, Time>>() == "unknown dimension");

}  // namespace

TEST_CASE("dimension algebra composes at compile time", "[dimensions]") {
    // All assertions in this file are static_asserts; reaching this line means
    // they all held. The case exists so CTest can report that they ran.
    SUCCEED("dimension algebra static_asserts compiled");
}
