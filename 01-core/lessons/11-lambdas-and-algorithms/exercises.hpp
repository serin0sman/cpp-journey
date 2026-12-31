#pragma once
// WHERE TO WRITE: exercises.cpp, which has the instructions.
// The one exception is exercise 5 (make_counter), which you write in this file.
//
// Lesson 11: lambdas and algorithms. Define the functions in exercises.cpp
// (make_counter is defined here).

#include <cstddef>  // std::size_t
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

struct Book {
    std::string code;
    std::string title;
    double price{};
    int copies{};
};

// Exercise 1. How many words have more than `min_length` characters.
std::size_t count_longer_than(const std::vector<std::string>& words, std::size_t min_length);

// Exercise 2. A copy of the first book with this code, if there is one.
std::optional<Book> find_by_code(const std::vector<Book>& books, std::string_view code);

// Exercise 3. Most expensive first; books with equal price in title order (A to Z).
void sort_for_shelf(std::vector<Book>& books);

// Exercise 4. The sum of price * copies over all books.
double stock_value(const std::vector<Book>& books);

// Exercise 5. A callable that returns `first`, then first + 1, and so on, one
// step per call. Two counters do not affect each other.
// ---- YOUR TASK (exercise 5): make_counter -------------------------------
// Takes:   first (int): where to start counting
// Returns: a lambda that gives first, then first + 1, and so on, one per
//          call
// Example: make_counter(5) gives 5, 6, 7
// Hint:    [first]() mutable { ... }
inline auto make_counter(int first) {
    (void)first;
    return []() -> int { throw std::logic_error("TODO: make_counter"); };
}

// Exercise 6. The squares of the even numbers, in their original order.
std::vector<int> even_squares(const std::vector<int>& numbers);
