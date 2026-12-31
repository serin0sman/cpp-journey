#include "exercises.hpp"

// HOW TO USE THIS FILE
// Do the YOUR TASK blocks from top to bottom. In each function, delete the
// placeholder lines between { and } (`(void)...`, `throw ...`, `// TODO`) and
// write your own code. Keep the function's first line unless the task says to
// change it. Add any #include you need at the top.

// ---- YOUR TASK (exercise 1): trim ---------------------------------------
// Takes:   text (std::string_view)
// Returns: std::string_view, text without whitespace at both ends, pointing
//          into text
// Example: "  a b  " gives "a b"
// Hint:    find_first_not_of and find_last_not_of. All whitespace: return
//          an empty view.
std::string_view trim(std::string_view text) {
    (void)text;
    throw std::logic_error("TODO: trim");
}

// ---- YOUR TASK (exercise 2): parse_int ----------------------------------
// Takes:   text (std::string_view)
// Returns: std::optional<int>, the number, only if ALL of text is one int
//          that fits. Otherwise std::nullopt.
// Example: "12" and "-3" work. " 12", "12x", "+12" do not.
// Hint:    std::from_chars (from <charconv>): require no error and that it
//          reached the end.
std::optional<int> parse_int(std::string_view text) {
    (void)text;
    throw std::logic_error("TODO: parse_int");
}

// ---- YOUR TASK (exercise 3): split --------------------------------------
// Takes:   line (std::string_view). separator (char)
// Returns: vector of string_view, the pieces between separators, empty ones
//          kept
// Example: "a,,b" gives "a", "", "b". "" gives one empty piece.
std::vector<std::string_view> split(std::string_view line, char separator) {
    (void)line;
    (void)separator;
    throw std::logic_error("TODO: split");
}

// ---- YOUR TASK (exercise 4): format_readings ----------------------------
// Takes:   readings (vector of double)
// Returns: std::string such as "[3, 9.81, 1e-18]", or "[]" if there are
//          none
// Hint:    Write into a std::ostringstream (from <sstream>) and return
//          .str().
std::string format_readings(const std::vector<double>& readings) {
    (void)readings;
    throw std::logic_error("TODO: format_readings");
}

// ---- YOUR TASK (exercise 5): format_duration ----------------------------
// Takes:   total_seconds (int): 0 or more
// Returns: std::string such as "1h30m15s". Zero parts are left out; 0 gives
//          "0s".
// Hint:    hours = total / 3600, minutes = total % 3600 / 60, seconds =
//          total % 60.
std::string format_duration(int total_seconds) {
    (void)total_seconds;
    throw std::logic_error("TODO: format_duration");
}

// ---- YOUR TASK (exercise 6): parse_duration -----------------------------
// Takes:   text (std::string_view): groups of digits + h, m or s, such as
//          "1h30m15s"
// Returns: int, the total number of seconds
// Do:      Throw DurationError(position, message) for:
//          - empty text: position 0
//          - a group not starting with a digit: that character
//          - digits with no unit: where the unit should be
//          - a unit that is not h, m or s: that character
//          - a number too big for an int: its first digit
//          - a total past the largest int: the first digit of the group
//            that did it
// Example: "1h15" throws at position 4
// Hint:    Check the first character is a digit yourself: from_chars also
//          accepts '-'.
int parse_duration(std::string_view text) {
    (void)text;
    throw std::logic_error("TODO: parse_duration");
}
