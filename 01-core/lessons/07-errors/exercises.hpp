#pragma once
// WHERE TO WRITE: exercises.cpp, which has the instructions.
// You also add the data members of ColourError in this file (see below).
//
// Lesson 07: errors. Define these in exercises.cpp.

#include <cstddef>  // std::size_t
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

// Exercise 1. a / b. Throws std::invalid_argument when b == 0, and
// std::overflow_error when the quotient does not fit in an int.
int checked_divide(int a, int b);

// Exercise 2. The same quotient, but empty instead of an exception.
std::optional<int> try_divide(int a, int b) noexcept;

// Exercise 3. An exception that carries data a program can act on, on top of
// the message that what() returns.
enum class ColourErrorKind { missing_hash, wrong_length, bad_digit };

class ColourError : public std::runtime_error {
public:
    ColourError(ColourErrorKind kind, std::size_t position, const std::string& message);
    ColourErrorKind kind() const noexcept;
    std::size_t position() const noexcept;

private:
    // ---- YOUR TASK (exercise 3): ColourError members --------------------
    // Do:      Add a ColourErrorKind member and a std::size_t member for
    //          the position.
};

// Exercise 4. Read "#RRGGBB" (hex digits, either case; nothing else around it).
// On bad input throw ColourError, checking in this order:
//   missing_hash  text does not start with '#'                  position 0
//   wrong_length  not exactly 7 characters                      position min(size, 7)
//   bad_digit     a character after '#' is not a hex digit      position of the first one
// The message may be any helpful text.
struct Colour {
    int red{0};
    int green{0};
    int blue{0};
};

Colour parse_colour(std::string_view text);

// Exercise 5. "ok" when parse_colour accepts the text, otherwise the kind's
// name and the position, exactly like this: "bad_digit at 3".
std::string describe_colour(std::string_view text);
