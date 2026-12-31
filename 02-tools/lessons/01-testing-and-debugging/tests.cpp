#include "exercises.hpp"
#include "mutants.hpp"

#include <catch2/catch_test_macros.hpp>

#include <string>

TEST_CASE("exercise 1: mean_temperature truncates toward zero", "[ex1]") {
    CHECK(mean_temperature({1, 2, 4}) == 2);
    CHECK(mean_temperature({7}) == 7);
    CHECK(mean_temperature({-3, -4, -8}) == -5);
    CHECK(mean_temperature({-1, -2}) == -1);
    CHECK_THROWS_AS(mean_temperature({}), std::invalid_argument);
}

TEST_CASE("exercise 1: restock changes the caller's items", "[ex1]") {
    std::vector<Item> items{{"nut", 1}, {"bolt", 0}};
    restock(items, 5);
    CHECK(items[0].stock == 6);
    CHECK(items[1].stock == 5);
}

TEST_CASE("exercise 1: best_window looks at every window", "[ex1]") {
    CHECK(best_window({1, 1, 1, 9, 9}, 2) == 18);
    CHECK(best_window({9, 9, 1, 1}, 2) == 18);
    CHECK(best_window({4}, 1) == 4);
    CHECK(best_window({-5, -2, -9}, 1) == -2);
    CHECK(best_window({2, 3}, 2) == 5);
}

TEST_CASE("exercise 1: has_visited does not add entries", "[ex1]") {
    std::map<std::string, int> visits{{"ada", 2}, {"bo", 0}};
    CHECK(has_visited(visits, "ada"));
    CHECK_FALSE(has_visited(visits, "bo"));
    CHECK_FALSE(has_visited(visits, "cy"));
    CHECK(visits.size() == 2);
}

TEST_CASE("exercise 2: the checker accepts an honest days_in_month", "[ex2]") {
    CHECK(accepts_days_in_month(&mutants::days_honest));
}

TEST_CASE("exercise 2: the checker rejects every impostor", "[ex2]") {
    const DaysFn impostors[] = {&mutants::days_1, &mutants::days_2, &mutants::days_3,
                                &mutants::days_4, &mutants::days_5, &mutants::days_6,
                                &mutants::days_7};
    int number = 0;
    for (const DaysFn impostor : impostors) {
        ++number;
        INFO("impostor days_" << number << " got past the checker");
        CHECK_FALSE(accepts_days_in_month(impostor));
    }
}

TEST_CASE("exercise 3: the checker accepts an honest stack", "[ex3]") {
    CHECK(accepts_bounded_stack<mutants::StackHonest>());
}

TEST_CASE("exercise 3: the checker rejects stacks that break a rule", "[ex3]") {
    CHECK_FALSE(accepts_bounded_stack<mutants::Stack1>());
    CHECK_FALSE(accepts_bounded_stack<mutants::Stack2>());
    CHECK_FALSE(accepts_bounded_stack<mutants::Stack3>());
    CHECK_FALSE(accepts_bounded_stack<mutants::Stack4>());
    CHECK_FALSE(accepts_bounded_stack<mutants::Stack5>());
    CHECK_FALSE(accepts_bounded_stack<mutants::Stack6>());
    CHECK_FALSE(accepts_bounded_stack<mutants::Stack7>());
}

TEST_CASE("exercise 5: the checker accepts both honest means", "[ex5]") {
    CHECK(accepts_mean(&mutants::mean_forward));
    CHECK(accepts_mean(&mutants::mean_backward));
}

TEST_CASE("exercise 5: the checker rejects every inaccurate mean", "[ex5]") {
    const MeanFn impostors[] = {&mutants::mean_1, &mutants::mean_2, &mutants::mean_3,
                                &mutants::mean_4, &mutants::mean_5, &mutants::mean_6,
                                &mutants::mean_7};
    int number = 0;
    for (const MeanFn impostor : impostors) {
        ++number;
        INFO("impostor mean_" << number << " got past the checker");
        CHECK_FALSE(accepts_mean(impostor));
    }
}

TEST_CASE("exercise 4: lesson.cmake defines the three values", "[ex4]") {
#if defined(APP_NAME) && defined(APP_VERSION) && defined(APP_BUILD)
    CHECK(std::string(APP_NAME) == "probe");
    CHECK(std::string(APP_VERSION) == "0.3.0");
    CHECK_FALSE(std::string(APP_BUILD).empty());
#else
    FAIL("APP_NAME, APP_VERSION and APP_BUILD are not all defined: see lesson.cmake");
#endif
}

TEST_CASE("exercise 4: build_label uses the values from the build", "[ex4]") {
    const std::string label = build_label();
#if defined(APP_BUILD)
    CHECK(label == std::string("probe 0.3.0 [") + APP_BUILD + "]");
#else
    FAIL("APP_BUILD is not defined: see lesson.cmake");
#endif
}
