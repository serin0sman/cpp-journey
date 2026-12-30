// Quantity value semantics, arithmetic, comparisons and powers.
//
// The static_asserts at the top pin down the API's type-level contract
// (return dimensions, value semantics, explicit conversions). The TEST_CASEs
// at the bottom are the runtime spec for the TODO stubs in quantity.hpp and
// units.hpp.
//
// R6 self-check: the stubs are deliberately non-constexpr (they throw), so the
// suite only checks runtime behaviour. Once you implement the operations and
// mark them constexpr, move these checks out of the comment — they must
// compile in C++20:
//
//   static_assert((2.0_m + 3.0_m).value() == 5.0);
//   static_assert((2.0_m / 1.0_s).value() == 2.0);
//   static_assert((1.0_km).in<Meter>() == 1000.0);
//   static_assert(pow<2>(3.0_m).value() == 9.0);
//   static_assert((2.0_m == 2.0_m));
//
// (The assignment's "Definition of done" asks you to make this compile.)

#include <quantity/quantity.hpp>
#include <quantity/units.hpp>

#include <string>
#include <type_traits>
#include <utility>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using namespace quantity;
using namespace quantity::literals;
using Catch::Matchers::WithinRel;

namespace {

// --- return dimensions (signatures are provided; bodies are not) ----------

static_assert(std::is_same_v<decltype(2.0_m + 3.0_m), Quantity<Length>>);
static_assert(std::is_same_v<decltype(5.0_m - 2.0_m), Quantity<Length>>);
static_assert(std::is_same_v<decltype(-2.0_m), Quantity<Length>>);
static_assert(std::is_same_v<decltype(3.0_m * 4.0_m), Quantity<Area>>);
static_assert(std::is_same_v<decltype(6.0_m / 2.0_s), Quantity<Velocity>>);
static_assert(std::is_same_v<decltype(2.0_m * 3.0_s),
                             Quantity<multiply_dimensions<Length, Time>>>);
static_assert(std::is_same_v<decltype(2.0 * 3.0_m), Quantity<Length>>);
static_assert(std::is_same_v<decltype(3.0_m * 2.0), Quantity<Length>>);
static_assert(std::is_same_v<decltype(6.0_m / 2.0), Quantity<Length>>);
static_assert(std::is_same_v<decltype(1.0 / 2.0_s), Quantity<Frequency>>);
static_assert(std::is_same_v<decltype(pow<2>(3.0_m)), Quantity<Area>>);
static_assert(std::is_same_v<decltype(pow<-1>(2.0_s)), Quantity<Frequency>>);
static_assert(std::is_same_v<decltype(pow<0>(2.0_m)), Quantity<Dimensionless>>);
static_assert(std::is_same_v<decltype(std::declval<Quantity<Length>&>() += 1.0_m),
                             Quantity<Length>&>);
static_assert(std::is_same_v<decltype(Quantity<Length>::from<Kilometer>(1.0)),
                             Quantity<Length>>);
static_assert(std::is_same_v<decltype(std::declval<const Quantity<Length>&>().in<Kilometer>()),
                             double>);

// --- value semantics --------------------------------------------------------

static_assert(sizeof(Quantity<Length>) == sizeof(double));
static_assert(std::is_trivially_copyable_v<Quantity<Length>>);
static_assert(std::is_standard_layout_v<Quantity<Length>>);
static_assert(std::is_trivially_copyable_v<Quantity<Length, int>>);

// --- conversion rules -------------------------------------------------------

static_assert(std::is_convertible_v<Quantity<Length>, Quantity<Length>>);
static_assert(!std::is_convertible_v<Quantity<Length, double>, Quantity<Length, int>>);
static_assert(std::is_constructible_v<Quantity<Length, int>, Quantity<Length, double>>);
static_assert(!std::is_convertible_v<Quantity<Length, int>, Quantity<Length, double>>);
static_assert(!std::is_convertible_v<Quantity<Time>, Quantity<Length>>);
static_assert(!std::is_constructible_v<Quantity<Length>, Quantity<Time>>);

}  // namespace

TEST_CASE("construction and value access", "[quantity][value]") {
    const Quantity<Length> zero;
    CHECK(zero.value() == 0.0);

    const Quantity<Length> two{2.0};
    CHECK(two.value() == 2.0);

    const Quantity<Length> three{3.0};
    CHECK(three.value() == 3.0);

    CHECK(Quantity<Length>{}.value() == 0.0);
    CHECK((Quantity<Area>{4.0}).value() == 4.0);
}

TEST_CASE("copies and moves preserve the value", "[quantity][value]") {
    const Quantity<Length> original{4.5};

    Quantity<Length> copy = original;
    CHECK(copy.value() == 4.5);

    Quantity<Length> moved = std::move(copy);
    CHECK(moved.value() == 4.5);

    Quantity<Length> assigned{1.0};
    assigned = original;
    CHECK(assigned.value() == 4.5);

    Quantity<Length> move_assigned{1.0};
    move_assigned = std::move(moved);
    CHECK(move_assigned.value() == 4.5);
}

TEST_CASE("representation conversions are explicit", "[quantity][conversions]") {
    const Quantity<Length> precise{2.9};
    const Quantity<Length, int> whole{precise};
    CHECK(whole.value() == 2);

    const Quantity<Length, double> widened{whole};
    CHECK(widened.value() == 2.0);

    const Quantity<Length, float> single{precise};
    CHECK(single.value() == 2.9f);
}

TEST_CASE("same-dimension addition and subtraction", "[quantity][arithmetic]") {
    CHECK_THAT((2.0_m + 3.0_m).value(), WithinRel(5.0, 1e-12));
    CHECK_THAT((5.0_m - 2.0_m).value(), WithinRel(3.0, 1e-12));
    CHECK_THAT((-2.0_m).value(), WithinRel(-2.0, 1e-12));
    CHECK_THAT((1.0_km + 500.0_m).value(), WithinRel(1500.0, 1e-12));
    CHECK_THAT((1.0_km - 500.0_m).value(), WithinRel(500.0, 1e-12));
}

TEST_CASE("compound assignment keeps the dimension", "[quantity][arithmetic]") {
    Quantity<Length> q{2.0};
    q += 1.5_m;
    CHECK_THAT(q.value(), WithinRel(3.5, 1e-12));
    q -= 0.5_m;
    CHECK_THAT(q.value(), WithinRel(3.0, 1e-12));
    q += Quantity<Length>{1.0};
    CHECK_THAT(q.value(), WithinRel(4.0, 1e-12));
}

TEST_CASE("multiplication and division compose dimensions", "[quantity][arithmetic]") {
    CHECK_THAT((3.0_m * 4.0_m).value(), WithinRel(12.0, 1e-12));
    CHECK_THAT((6.0_m / 2.0_s).value(), WithinRel(3.0, 1e-12));
    CHECK_THAT((2.0_m * 3.0_s).value(), WithinRel(6.0, 1e-12));
    CHECK_THAT((12.0_m / 3.0_m).value(), WithinRel(4.0, 1e-12));
    CHECK_THAT((10.0_m / 2.0_s / 5.0_s).value(), WithinRel(1.0, 1e-12));

    // kg * m / s^2 is a force.
    CHECK_THAT((1.0_kg * 1.0_m / (1.0_s * 1.0_s)).value(), WithinRel(1.0, 1e-12));
    CHECK_THAT((2.0_kg * 3.0_m / (1.0_s * 1.0_s)).value(), WithinRel(6.0, 1e-12));
}

TEST_CASE("scalar arithmetic and inversion", "[quantity][arithmetic]") {
    CHECK_THAT((2.0 * 3.0_m).value(), WithinRel(6.0, 1e-12));
    CHECK_THAT((3.0_m * 2.0).value(), WithinRel(6.0, 1e-12));
    CHECK_THAT((6.0_m / 2.0).value(), WithinRel(3.0, 1e-12));
    CHECK_THAT((2.0_m * 3).value(), WithinRel(6.0, 1e-12));
    CHECK_THAT((1.0 / 2.0_s).in<Hertz>(), WithinRel(0.5, 1e-12));
    CHECK_THAT((1.0 / 0.25_s).in<Hertz>(), WithinRel(4.0, 1e-12));
}

TEST_CASE("integer powers", "[quantity][arithmetic]") {
    CHECK_THAT(pow<2>(3.0_m).value(), WithinRel(9.0, 1e-12));
    CHECK_THAT(pow<3>(2.0_m).value(), WithinRel(8.0, 1e-12));
    CHECK_THAT(pow<0>(5.0_m).value(), WithinRel(1.0, 1e-12));
    CHECK_THAT(pow<-1>(2.0_s).in<Hertz>(), WithinRel(0.5, 1e-12));
    CHECK_THAT(pow<-2>(2.0_m).value(), WithinRel(0.25, 1e-12));
    CHECK_THAT(pow<2>(2.0_m / 1.0_s).value(), WithinRel(4.0, 1e-12));
}

TEST_CASE("comparisons", "[quantity][comparison]") {
    CHECK(2.0_m == 2.0_m);
    CHECK_FALSE(2.0_m == 3.0_m);
    CHECK(2.0_m != 3.0_m);
    CHECK_FALSE(2.0_m != 2.0_m);

    CHECK(1.0_km == 1000.0_m);
    CHECK(500.0_m < 1.0_km);
    CHECK(1.0_km > 500.0_m);
    CHECK(2.0_m <= 2.0_m);
    CHECK(2.0_m >= 2.0_m);
    CHECK_FALSE(3.0_s < 2.0_s);
    CHECK(2.0_s <= 3.0_s);
    CHECK(3.0_s >= 2.0_s);
}
