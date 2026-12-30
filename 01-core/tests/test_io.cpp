// Formatting tests (`to_string`, `operator<<`) and format -> parse round-trips.
//
// The canonical output format is specified at the top of include/quantity/io.hpp:
// value formatted with a default `std::ostringstream`, then a space and the SI
// base-unit expression in the order kg, m, s, A, K, mol, cd.

#include <quantity/io.hpp>
#include <quantity/parse.hpp>
#include <quantity/units.hpp>

#include <sstream>
#include <string>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using namespace quantity;
using namespace quantity::literals;
using Catch::Matchers::WithinRel;

TEST_CASE("to_string formats values and canonical SI units", "[io]") {
    CHECK(to_string(3.0_m) == "3 m");
    CHECK(to_string(9.81_m / 1.0_s) == "9.81 m/s");
    CHECK(to_string(2.0_m * 3.0_m) == "6 m^2");
    CHECK(to_string(2.0_m / (1.0_s * 1.0_s)) == "2 m/s^2");

    CHECK(to_string(1.0_kg * 1.0_m / (1.0_s * 1.0_s)) == "1 kg*m/s^2");
    CHECK(to_string(1.0_kg / (1.0_m * 1.0_s * 1.0_s)) == "1 kg/m/s^2");
    CHECK(to_string(1.0 / 2.0_s) == "0.5 s^-1");

    // Quantities are canonical SI: 1 km formats as 1000 m.
    CHECK(to_string(1.0_km) == "1000 m");

    // Dimensionless quantities have no unit suffix.
    CHECK(to_string(Quantity<Dimensionless>{4.0}) == "4");

    // The formatter is generic over the representation.
    CHECK(to_string(Quantity<Length, float>{2.5f}) == "2.5 m");
}

TEST_CASE("operator<< matches to_string", "[io]") {
    std::ostringstream out;
    out << 2.5_m;
    CHECK(out.str() == "2.5 m");

    out.str("");
    out << 1.0_kg / (1.0_m * 1.0_s * 1.0_s);
    CHECK(out.str() == "1 kg/m/s^2");

    out.str("");
    out << Quantity<Dimensionless>{-1.5};
    CHECK(out.str() == "-1.5");
}

TEST_CASE("formatted quantities parse back to the same value", "[io][parse]") {
    const auto acceleration = 9.81_m / (1.0_s * 1.0_s);
    const auto acceleration_back =
        parse_quantity<Acceleration>(to_string(acceleration));
    CHECK_THAT(acceleration_back.value(), WithinRel(acceleration.value(), 1e-12));

    const auto force = 10.0_kg * 1.0_m / (1.0_s * 1.0_s);
    const auto force_back = parse_quantity<Force>(to_string(force));
    CHECK_THAT(force_back.value(), WithinRel(force.value(), 1e-12));

    const auto pressure = 1.0_kg / (1.0_m * 1.0_s * 1.0_s);
    const auto pressure_back = parse_quantity<Pressure>(to_string(pressure));
    CHECK_THAT(pressure_back.value(), WithinRel(pressure.value(), 1e-12));

    const auto frequency = 1.0 / 2.0_s;
    const auto frequency_back = parse_quantity<Frequency>(to_string(frequency));
    CHECK_THAT(frequency_back.value(), WithinRel(frequency.value(), 1e-12));
}
