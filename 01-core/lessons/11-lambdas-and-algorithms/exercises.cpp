#include "exercises.hpp"

// HOW TO USE THIS FILE
// Do the YOUR TASK blocks from top to bottom. In each function, delete the
// placeholder lines between { and } (`(void)...`, `throw ...`, `// TODO`) and
// write your own code. Keep the function's first line unless the task says to
// change it. Add any #include you need at the top.

// ---- YOUR TASK (exercise 1): count_longer_than --------------------------
// Takes:   words (vector of strings). min_length (std::size_t)
// Returns: std::size_t, how many words have MORE than min_length characters
// Hint:    std::ranges::count_if (from <algorithm>) with a lambda.
std::size_t count_longer_than(const std::vector<std::string>& words, std::size_t min_length) {
    (void)words;
    (void)min_length;
    throw std::logic_error("TODO: count_longer_than");
}

// ---- YOUR TASK (exercise 2): find_by_code -------------------------------
// Takes:   books (vector of Book). code (std::string_view)
// Returns: std::optional<Book>, a copy of the first book with that code, or
//          std::nullopt
// Hint:    std::ranges::find_if
std::optional<Book> find_by_code(const std::vector<Book>& books, std::string_view code) {
    (void)books;
    (void)code;
    throw std::logic_error("TODO: find_by_code");
}

// ---- YOUR TASK (exercise 3): sort_for_shelf -----------------------------
// Takes:   books (std::vector<Book>&)
// Returns: nothing
// Do:      Sort them by price, most expensive first. Same price: title A to
//          Z.
// Hint:    std::ranges::sort with a lambda that returns true when its first
//          book goes before its second.
void sort_for_shelf(std::vector<Book>& books) {
    (void)books;
    throw std::logic_error("TODO: sort_for_shelf");
}

// ---- YOUR TASK (exercise 4): stock_value --------------------------------
// Takes:   books (vector of Book)
// Returns: double, price * copies, added up over all books
// Hint:    Start the sum at 0.0, not 0.
double stock_value(const std::vector<Book>& books) {
    (void)books;
    throw std::logic_error("TODO: stock_value");
}

// ---- YOUR TASK (exercise 6): even_squares -------------------------------
// Takes:   numbers (vector of int)
// Returns: std::vector<int>, the squares of the even numbers, in the same
//          order
// Example: {1,2,3,4} gives {4,16}
// Hint:    std::views::filter and std::views::transform (from <ranges>).
std::vector<int> even_squares(const std::vector<int>& numbers) {
    (void)numbers;
    throw std::logic_error("TODO: even_squares");
}
