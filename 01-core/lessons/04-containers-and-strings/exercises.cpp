#include "exercises.hpp"

// HOW TO USE THIS FILE
// Do the YOUR TASK blocks from top to bottom. In each function, delete the
// placeholder lines between { and } (`(void)...`, `throw ...`, `// TODO`) and
// write your own code. Keep the function's first line unless the task says to
// change it. Add any #include you need at the top.

// ---- YOUR TASK (exercise 1): join ---------------------------------------
// Takes:   parts (vector of strings). separator (std::string_view)
// Returns: std::string, the parts with separator between neighbours
// Example: {"a","b","c"} with ", " gives "a, b, c"
// Hint:    Add the separator before every part except the first.
std::string join(const std::vector<std::string>& parts, std::string_view separator) {
    (void)parts;
    (void)separator;
    throw std::logic_error("TODO: join");
}

// ---- YOUR TASK (exercise 2): first_repeat -------------------------------
// Takes:   values (vector of int)
// Returns: std::optional<int>, reading left to right, the first value seen
//          before. std::nullopt if all differ.
// Example: {3, 1, 4, 1, 3} returns 1
// Hint:    Keep a std::set<int> (from <set>) of the values seen.
std::optional<int> first_repeat(const std::vector<int>& values) {
    (void)values;
    throw std::logic_error("TODO: first_repeat");
}

// ---- YOUR TASK (exercise 3): find_score ---------------------------------
// Takes:   scores (map from name to score). name (std::string_view)
// Returns: std::optional<int>, that name's score, or std::nullopt
// Do:      Do not add anything to the map.
// Hint:    scores.find(std::string(name)) gives end() if missing, otherwise
//          ->second is the score.
std::optional<int> find_score(const std::map<std::string, int>& scores, std::string_view name) {
    (void)scores;
    (void)name;
    throw std::logic_error("TODO: find_score");
}

// ---- YOUR TASK (exercise 4): remove_negatives ---------------------------
// Takes:   values (std::vector<int>&): the caller's vector
// Returns: nothing
// Do:      Erase every negative number from values, keeping the others in
//          order.
// Example: {1,-2,-3,4,0,-5} becomes {1,4,0}
// Hint:    values.erase(it) returns the next position, so only step forward
//          when you did not erase.
void remove_negatives(std::vector<int>& values) {
    (void)values;
    throw std::logic_error("TODO: remove_negatives");
}

// ---- YOUR TASK (exercise 5): first_word ---------------------------------
// Takes:   text (std::string_view)
// Returns: std::string_view, the first run of non-space characters,
//          pointing into text. Empty if there is none.
// Do:      1. Find the first non-space (find_first_not_of); if none, return
//             an empty view.
//          2. Find the next space after it (find).
//          3. Return the part between them (substr).
// Example: "  hello world" gives "hello"
std::string_view first_word(std::string_view text) {
    (void)text;
    throw std::logic_error("TODO: first_word");
}

// ---- YOUR TASK (exercise 6): count_words --------------------------------
// Takes:   text (std::string_view): words separated by spaces
// Returns: std::map<std::string, int>, each word and how often it occurs
//          (case matters)
// Do:      Repeat: take first_word(text); stop if empty; add 1 to its
//          count; cut text up to the END of that word off the front.
// Example: "the cat and the hat" gives and:1, cat:1, hat:1, the:2
// Hint:    There may be spaces before the word: word.data() - text.data()
//          is how many.
std::map<std::string, int> count_words(std::string_view text) {
    (void)text;
    throw std::logic_error("TODO: count_words");
}
