#pragma once
// WHERE TO WRITE: exercises.cpp, which has the instructions.
//
// Lesson 13: text parsing and formatting. Define the functions in exercises.cpp.

#include <cstddef>  // std::size_t
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

// Exercise 1. `text` without leading and trailing whitespace, as a view into the
// same characters.
std::string_view trim(std::string_view text);

// Exercise 2. The int that `text` spells, if the WHOLE text is one int that
// fits: "12" and "-3" yes; "", " 12", "12x", "+12", "99999999999" no.
std::optional<int> parse_int(std::string_view text);

// Exercise 3. The pieces of `line` between separators. Empty pieces are kept:
// "a,,b" gives "a", "", "b", and "" gives one empty piece.
std::vector<std::string_view> split(std::string_view line, char separator);

// Exercise 4. "[3, 9.81, 1e-18]": each number as a default std::ostringstream
// writes it. No numbers gives "[]".
std::string format_readings(const std::vector<double>& readings);

// Exercise 5. 5415 -> "1h30m15s". Parts that are zero are left out, and 0
// gives "0s". total_seconds is never negative.
std::string format_duration(int total_seconds);

// Exercise 6. The reverse: the number of seconds in text such as "1h30m15s".
// The text is one or more groups of <digits><unit>, unit 'h', 'm' or 's', with
// nothing else. Groups may come in any order and add up.
// Throws DurationError; position() is a byte index into `text`:
//   empty text                       0
//   a group not starting in a digit  that character
//   digits with no unit after them   where the unit should be (maybe size())
//   a unit that is not h, m or s     that character
//   a number too big for an int      its first digit
//   a group that would push the      that group's first digit ("1000000h"
//   total past the largest int       is one). Check without overflowing (L02).
class DurationError : public std::runtime_error {
public:
    DurationError(std::size_t position, const std::string& message)
        : std::runtime_error(message), position_(position) {}
    std::size_t position() const noexcept { return position_; }

private:
    std::size_t position_;
};

int parse_duration(std::string_view text);
