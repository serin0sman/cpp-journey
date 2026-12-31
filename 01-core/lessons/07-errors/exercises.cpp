#include "exercises.hpp"

// Replace each body. The (void) lines only silence "unused parameter".

// YOUR TASK: exercise 1
int checked_divide(int a, int b) {
    (void)a;
    (void)b;
    throw std::logic_error("TODO: checked_divide");
}

// YOUR TASK: exercise 2
std::optional<int> try_divide(int a, int b) noexcept {
    (void)a;
    (void)b;
    // TODO (a noexcept function must not throw, so this stub just returns empty)
    return std::nullopt;
}

// YOUR TASK: exercise 3. Store what you are given.
ColourError::ColourError(ColourErrorKind kind, std::size_t position, const std::string& message)
    : std::runtime_error(message) {
    (void)kind;
    (void)position;
}

// YOUR TASK: exercise 3
ColourErrorKind ColourError::kind() const noexcept {
    return ColourErrorKind::missing_hash;  // TODO
}

// YOUR TASK: exercise 3
std::size_t ColourError::position() const noexcept {
    return 0;  // TODO
}

// YOUR TASK: exercise 4
Colour parse_colour(std::string_view text) {
    (void)text;
    throw std::logic_error("TODO: parse_colour");
}

// YOUR TASK: exercise 5
std::string describe_colour(std::string_view text) {
    (void)text;
    throw std::logic_error("TODO: describe_colour");
}
