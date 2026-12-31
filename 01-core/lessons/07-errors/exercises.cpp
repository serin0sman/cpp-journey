#include "exercises.hpp"

// HOW TO USE THIS FILE
// Do the YOUR TASK blocks from top to bottom. In each function, delete the
// placeholder lines between { and } (`(void)...`, `throw ...`, `// TODO`) and
// write your own code. Keep the function's first line unless the task says to
// change it. Add any #include you need at the top.

// ---- YOUR TASK (exercise 1): checked_divide -----------------------------
// Takes:   a, b (int)
// Returns: int, a / b
// Do:      Throw std::invalid_argument if b is 0, and std::overflow_error
//          if the result does not fit in an int.
// Hint:    Only the smallest int divided by -1 does not fit.
int checked_divide(int a, int b) {
    (void)a;
    (void)b;
    throw std::logic_error("TODO: checked_divide");
}

// ---- YOUR TASK (exercise 2): try_divide ---------------------------------
// Takes:   a, b (int)
// Returns: std::optional<int>, a / b, or std::nullopt where checked_divide
//          would throw
// Do:      No exception may leave this function.
// Hint:    Call checked_divide in `try`; return std::nullopt in `catch`.
std::optional<int> try_divide(int a, int b) noexcept {
    (void)a;
    (void)b;
    // TODO (a noexcept function must not throw, so this stub just returns empty)
    return std::nullopt;
}

// ---- YOUR TASK (exercise 3): ColourError constructor --------------------
// Takes:   kind (ColourErrorKind). position (std::size_t). message (string)
// Do:      Store kind and position in your members. The message is already
//          handled.
// Hint:    Add them to the initialiser list and delete the (void) lines.
ColourError::ColourError(ColourErrorKind kind, std::size_t position, const std::string& message)
    : std::runtime_error(message) {
    (void)kind;
    (void)position;
}

// ---- YOUR TASK (exercise 3): ColourError::kind --------------------------
// Takes:   nothing
// Returns: ColourErrorKind, the stored kind
ColourErrorKind ColourError::kind() const noexcept {
    return ColourErrorKind::missing_hash;  // TODO
}

// ---- YOUR TASK (exercise 3): ColourError::position ----------------------
// Takes:   nothing
// Returns: std::size_t, the stored position
std::size_t ColourError::position() const noexcept {
    return 0;  // TODO
}

// ---- YOUR TASK (exercise 4): parse_colour -------------------------------
// Takes:   text (std::string_view), such as "#ff8000"
// Returns: Colour, {red, green, blue}
// Do:      Throw ColourError for the first of these problems:
//          - no '#' at the start: missing_hash, position 0
//          - not exactly 7 characters: wrong_length, position = the smaller
//            of the size and 7
//          - not a hex digit after '#': bad_digit, its position
// Example: "#ff8000" gives 255, 128, 0
// Hint:    Copy hex_digit_value from lesson 02 into an unnamed namespace.
//          Each colour is first digit * 16 + second.
Colour parse_colour(std::string_view text) {
    (void)text;
    throw std::logic_error("TODO: parse_colour");
}

// ---- YOUR TASK (exercise 5): describe_colour ----------------------------
// Takes:   text (std::string_view)
// Returns: std::string, "ok" if parse_colour accepts text, otherwise like
//          "bad_digit at 3"
// Hint:    Call parse_colour in `try`, catch `const ColourError&`, switch
//          on kind(), and use std::to_string(position()).
std::string describe_colour(std::string_view text) {
    (void)text;
    throw std::logic_error("TODO: describe_colour");
}
