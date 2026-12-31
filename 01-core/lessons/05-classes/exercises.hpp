#pragma once
// Lesson 05: classes. Member functions are defined in exercises.cpp.
// In several exercises you also change the class declarations below.

#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

// Exercise 1. A click counter that starts at 0.
// YOUR TASK: reading the count must also work on a `const Clicker`.
class Clicker {
public:
    void click();  // one more
    void reset();  // back to 0
    int value();   // the current count

private:
    int count_{0};
};

// Exercise 2. A wrapper so that a user number cannot be mixed up with a plain int.
// YOUR TASK: an int must not turn into a UserId by itself.
class UserId {
public:
    UserId(int raw);
    int value() const;  // the number it was built from

private:
    // YOUR TASK: data member(s)
};

// Exercise 3. A traffic light cycles red -> green -> amber -> red.
enum class Light { red, amber, green };

Light next(Light light);
std::string_view name(Light light);  // "red", "amber" or "green"

// Exercise 4. A time of day. It is ALWAYS valid: hour 0..23, minute 0..59.
// Any out-of-range input wraps around the clock: (25, -30) is 00:30.
// Preconditions: |hour|, |minute| <= 1'000'000 and |delta| <= 1'000'000'000.
class ClockTime {
public:
    ClockTime(int hour, int minute);
    int hour() const;
    int minute() const;
    void add_minutes(int delta);  // delta may be negative

private:
    // YOUR TASK: data member(s)
};

// Exercise 5. A bank account whose balance is never negative.
// YOUR TASK: keep the owner's name in a `const` data member.
class Account {
public:
    explicit Account(std::string owner);  // balance 0, empty history

    const std::string& owner() const;
    int balance() const;  // in cents

    // Each successful movement in order: deposits positive, withdrawals negative.
    const std::vector<int>& history() const;

    // Both return false and change nothing when cents <= 0.
    bool deposit(int cents);   // also false when the new balance would not fit in an int
    bool withdraw(int cents);  // also false when cents exceeds the balance

private:
    // YOUR TASK: data members
};
