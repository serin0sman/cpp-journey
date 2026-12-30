// Unit catalog, literals and conversions.
//
// The catalog and ratio checks are static_asserts (they pass as soon as the
// scaffold compiles). The literal and conversion cases are the runtime spec
// for the TODO stubs in units.hpp and Quantity::from / Quantity::in.

#include <quantity/units.hpp>

#include <algorithm>
#include <array>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using namespace quantity;
using namespace quantity::literals;
using Catch::Matchers::WithinRel;

namespace {

// --- type-level catalog checks (provided data) -----------------------------

static_assert(Meter::ratio::num == 1 && Meter::ratio::den == 1);
static_assert(Kilometer::ratio::num == 1000 && Kilometer::ratio::den == 1);
static_assert(Centimeter::ratio::num == 1 && Centimeter::ratio::den == 100);
static_assert(Millimeter::ratio::num == 1 && Millimeter::ratio::den == 1000);
static_assert(Kilogram::ratio::num == 1 && Kilogram::ratio::den == 1);
static_assert(Gram::ratio::num == 1 && Gram::ratio::den == 1000);
static_assert(Second::ratio::num == 1 && Second::ratio::den == 1);
static_assert(Millisecond::ratio::num == 1 && Millisecond::ratio::den == 1000);
static_assert(Minute::ratio::num == 60);
static_assert(Hour::ratio::num == 3600);
static_assert(Day::ratio::num == 86400);
static_assert(Year::ratio::num == 31557600);

static_assert(std::is_same_v<Meter::dimension, Length>);
static_assert(std::is_same_v<Kilogram::dimension, Mass>);
static_assert(std::is_same_v<Second::dimension, Time>);
static_assert(std::is_same_v<Ampere::dimension, Current>);
static_assert(std::is_same_v<Kelvin::dimension, Temperature>);
static_assert(std::is_same_v<Mole::dimension, Amount>);
static_assert(std::is_same_v<Candela::dimension, LuminousIntensity>);
static_assert(std::is_same_v<Newton::dimension, Force>);
static_assert(std::is_same_v<Joule::dimension, Energy>);
static_assert(std::is_same_v<Watt::dimension, Power>);
static_assert(std::is_same_v<Pascal::dimension, Pressure>);
static_assert(std::is_same_v<Hertz::dimension, Frequency>);
static_assert(std::is_same_v<Coulomb::dimension, Charge>);
static_assert(std::is_same_v<Volt::dimension, Voltage>);
static_assert(std::is_same_v<Ohm::dimension, Resistance>);

static_assert(kUnitCatalog.size() >= 20);
static_assert(unit_info<Meter>().num == 1);
static_assert(unit_info<Kilometer>().num == 1000);
static_assert(unit_info<Gram>().den == 1000);
static_assert(unit_info<Meter>().exponents == std::array<int, 7>{1, 0, 0, 0, 0, 0, 0});
static_assert(unit_info<Newton>().exponents == std::array<int, 7>{1, 1, -2, 0, 0, 0, 0});
static_assert(unit_info<Hertz>().exponents == std::array<int, 7>{0, 0, -1, 0, 0, 0, 0});
static_assert(unit_info<Meter>().symbol == "m");

template <class Unit>
void check_round_trip(double value) {
    const auto q = Quantity<typename Unit::dimension>::template from<Unit>(value);
    const double back = q.template in<Unit>();
    INFO("unit symbol: " << std::string(Unit::symbol) << ", value: " << value);
    CHECK_THAT(back, WithinRel(value, 1e-12));
}

}  // namespace

TEST_CASE("unit catalog has unique symbols and the expected coverage", "[units]") {
    REQUIRE(kUnitCatalog.size() >= 20);

    for (std::size_t i = 0; i < kUnitCatalog.size(); ++i) {
        for (std::size_t j = i + 1; j < kUnitCatalog.size(); ++j) {
            INFO("symbols collide: " << std::string(kUnitCatalog[i].symbol) << " and "
                                     << std::string(kUnitCatalog[j].symbol));
            CHECK(kUnitCatalog[i].symbol != kUnitCatalog[j].symbol);
        }
    }

    const std::vector<std::string_view> required = {
        "m",  "km", "cm", "mm", "kg", "g",  "s",  "ms", "min", "h",  "d",
        "yr", "A",  "K",  "mol", "cd", "N",  "J",  "W",  "Pa",  "Hz", "C",
        "V",  "ohm"};
    for (std::string_view symbol : required) {
        const auto found = std::find_if(
            kUnitCatalog.begin(), kUnitCatalog.end(),
            [symbol](const UnitInfo& info) { return info.symbol == symbol; });
        INFO("missing required unit symbol: " << std::string(symbol));
        CHECK(found != kUnitCatalog.end());
    }
}

TEST_CASE("every literal converts to its SI base unit", "[units][literals]") {
    CHECK_THAT((1.0_m).value(), WithinRel(1.0, 1e-12));
    CHECK_THAT((1.0_km).value(), WithinRel(1000.0, 1e-12));
    CHECK_THAT((1.0_cm).value(), WithinRel(0.01, 1e-12));
    CHECK_THAT((1.0_mm).value(), WithinRel(0.001, 1e-12));

    CHECK_THAT((1.0_kg).value(), WithinRel(1.0, 1e-12));
    CHECK_THAT((1.0_g).value(), WithinRel(0.001, 1e-12));

    CHECK_THAT((1.0_s).value(), WithinRel(1.0, 1e-12));
    CHECK_THAT((1.0_ms).value(), WithinRel(0.001, 1e-12));
    CHECK_THAT((1.0_min).value(), WithinRel(60.0, 1e-12));
    CHECK_THAT((1.0_h).value(), WithinRel(3600.0, 1e-12));
    CHECK_THAT((1.0_d).value(), WithinRel(86400.0, 1e-12));
    CHECK_THAT((1.0_yr).value(), WithinRel(31557600.0, 1e-12));

    CHECK_THAT((1.0_A).value(), WithinRel(1.0, 1e-12));
    CHECK_THAT((1.0_K).value(), WithinRel(1.0, 1e-12));
    CHECK_THAT((1.0_mol).value(), WithinRel(1.0, 1e-12));
    CHECK_THAT((1.0_cd).value(), WithinRel(1.0, 1e-12));

    CHECK_THAT((1.0_N).value(), WithinRel(1.0, 1e-12));
    CHECK_THAT((1.0_J).value(), WithinRel(1.0, 1e-12));
    CHECK_THAT((1.0_W).value(), WithinRel(1.0, 1e-12));
    CHECK_THAT((1.0_Pa).value(), WithinRel(1.0, 1e-12));
    CHECK_THAT((1.0_Hz).value(), WithinRel(1.0, 1e-12));
    CHECK_THAT((1.0_C).value(), WithinRel(1.0, 1e-12));
    CHECK_THAT((1.0_V).value(), WithinRel(1.0, 1e-12));
    CHECK_THAT((1.0_ohm).value(), WithinRel(1.0, 1e-12));
}

TEST_CASE("from<Unit> scales into SI and in<Unit> scales back", "[units][conversions]") {
    CHECK_THAT(Quantity<Length>::from<Kilometer>(1.5).value(), WithinRel(1500.0, 1e-12));
    CHECK_THAT(Quantity<Length>::from<Centimeter>(250.0).value(), WithinRel(2.5, 1e-12));
    CHECK_THAT(Quantity<Time>::from<Minute>(2.0).value(), WithinRel(120.0, 1e-12));
    CHECK_THAT(Quantity<Mass>::from<Gram>(500.0).value(), WithinRel(0.5, 1e-12));
    CHECK_THAT(Quantity<Force>::from<Newton>(3.0).value(), WithinRel(3.0, 1e-12));

    CHECK_THAT(Quantity<Length>::from<Kilometer>(2.0).in<Meter>(), WithinRel(2000.0, 1e-12));
    CHECK_THAT(Quantity<Length>::from<Meter>(2000.0).in<Kilometer>(), WithinRel(2.0, 1e-12));
    CHECK_THAT((1000.0_m).in<Kilometer>(), WithinRel(1.0, 1e-12));
    CHECK_THAT((100.0_cm).in<Meter>(), WithinRel(1.0, 1e-12));
    CHECK_THAT((1.0_kg).in<Gram>(), WithinRel(1000.0, 1e-12));
    CHECK_THAT((1.0_h).in<Minute>(), WithinRel(60.0, 1e-12));
    CHECK_THAT((1.0_h).in<Second>(), WithinRel(3600.0, 1e-12));
    CHECK_THAT((1.0_d).in<Hour>(), WithinRel(24.0, 1e-12));
    CHECK_THAT((1.0_yr).in<Day>(), WithinRel(365.25, 1e-9));
}

TEST_CASE("conversions round-trip within tolerance", "[units][conversions]") {
    check_round_trip<Meter>(2.5);
    check_round_trip<Kilometer>(2.5);
    check_round_trip<Centimeter>(2.5);
    check_round_trip<Millimeter>(2.5);
    check_round_trip<Kilogram>(2.5);
    check_round_trip<Gram>(2.5);
    check_round_trip<Second>(2.5);
    check_round_trip<Millisecond>(2.5);
    check_round_trip<Minute>(2.5);
    check_round_trip<Hour>(2.5);
    check_round_trip<Day>(2.5);
    check_round_trip<Year>(2.5);
    check_round_trip<Ampere>(2.5);
    check_round_trip<Kelvin>(2.5);
    check_round_trip<Mole>(2.5);
    check_round_trip<Candela>(2.5);
    check_round_trip<Newton>(2.5);
    check_round_trip<Joule>(2.5);
    check_round_trip<Watt>(2.5);
    check_round_trip<Pascal>(2.5);
    check_round_trip<Hertz>(2.5);
    check_round_trip<Coulomb>(2.5);
    check_round_trip<Volt>(2.5);
    check_round_trip<Ohm>(2.5);
}
