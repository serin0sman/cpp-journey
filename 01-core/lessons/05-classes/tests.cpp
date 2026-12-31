#include "exercises.hpp"

#include <limits>
#include <type_traits>
#include <vector>

#include <catch2/catch_test_macros.hpp>

namespace {

// True when `value()` can be called on a const object (lesson 12 explains this).
template <class T>
concept ReadableWhenConst = requires(const T& t) { t.value(); };

template <class T>
void check_const_value(const T& counter, int expected) {
    if constexpr (ReadableWhenConst<T>) {
        CHECK(counter.value() == expected);
    }
}

void check_time(const ClockTime& time, int hour, int minute) {
    INFO("expected " << hour << ":" << minute);
    CHECK(time.hour() == hour);
    CHECK(time.minute() == minute);
}

}  // namespace

TEST_CASE("exercise 1: Clicker counts and can be read when const", "[ex1]") {
    REQUIRE(ReadableWhenConst<Clicker>);
    Clicker counter;
    check_const_value(counter, 0);
    counter.click();
    counter.click();
    check_const_value(counter, 2);
    counter.reset();
    check_const_value(counter, 0);
    counter.click();
    check_const_value(counter, 1);
}

TEST_CASE("exercise 2: UserId is explicit and keeps its number", "[ex2]") {
    REQUIRE_FALSE(std::is_convertible_v<int, UserId>);
    const UserId id{42};
    CHECK(id.value() == 42);
    CHECK(UserId{-7}.value() == -7);
}

TEST_CASE("exercise 3: the light cycles and has names", "[ex3]") {
    CHECK(next(Light::red) == Light::green);
    CHECK(next(Light::green) == Light::amber);
    CHECK(next(Light::amber) == Light::red);
    CHECK(name(Light::red) == "red");
    CHECK(name(Light::amber) == "amber");
    CHECK(name(Light::green) == "green");
}

TEST_CASE("exercise 4: ClockTime is valid however it is built", "[ex4]") {
    check_time(ClockTime{9, 5}, 9, 5);
    check_time(ClockTime{23, 59}, 23, 59);
    check_time(ClockTime{10, 75}, 11, 15);
    check_time(ClockTime{25, 0}, 1, 0);
    check_time(ClockTime{-1, 0}, 23, 0);
    check_time(ClockTime{0, -1}, 23, 59);
    check_time(ClockTime{25, -30}, 0, 30);
    check_time(ClockTime{-49, -61}, 21, 59);
}

TEST_CASE("exercise 4: add_minutes keeps ClockTime valid", "[ex4]") {
    ClockTime time{23, 59};
    time.add_minutes(1);
    check_time(time, 0, 0);
    time.add_minutes(-1);
    check_time(time, 23, 59);
    time.add_minutes(0);
    check_time(time, 23, 59);
    time.add_minutes(-3000);
    check_time(time, 21, 59);

    ClockTime noon{12, 0};
    noon.add_minutes(1'000'000'000);
    check_time(noon, 22, 40);
}

TEST_CASE("exercise 5: Account starts empty and knows its owner", "[ex5]") {
    INFO("the owner should be a const member, which rules out assignment");
    CHECK_FALSE(std::is_copy_assignable_v<Account>);
    const Account account{"ana"};
    CHECK(account.owner() == "ana");
    CHECK(account.balance() == 0);
    CHECK(account.history().empty());
}

TEST_CASE("exercise 5: Account never goes negative", "[ex5]") {
    Account account{"bo"};
    CHECK(account.deposit(500));
    CHECK_FALSE(account.deposit(0));
    CHECK_FALSE(account.deposit(-20));
    CHECK_FALSE(account.withdraw(501));
    CHECK_FALSE(account.withdraw(0));
    CHECK_FALSE(account.withdraw(-20));
    CHECK(account.withdraw(200));
    CHECK(account.balance() == 300);
    CHECK(account.withdraw(300));
    CHECK(account.balance() == 0);
    CHECK_FALSE(account.withdraw(1));
    CHECK(account.history() == std::vector<int>{500, -200, -300});
}

TEST_CASE("exercise 5: Account refuses a deposit that would not fit", "[ex5]") {
    constexpr int largest = std::numeric_limits<int>::max();
    Account account{"cy"};
    CHECK(account.deposit(largest));
    CHECK_FALSE(account.deposit(1));
    CHECK_FALSE(account.deposit(largest));
    CHECK(account.balance() == largest);
    CHECK(account.history() == std::vector<int>{largest});

    CHECK(account.withdraw(1));
    CHECK(account.deposit(1));
    CHECK(account.balance() == largest);
}
