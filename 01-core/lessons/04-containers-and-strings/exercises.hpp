#pragma once
// WHERE TO WRITE: exercises.cpp, which has the instructions.
//
// Lesson 04: containers and strings. Define these in exercises.cpp.

#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

// Exercise 1. The parts glued together with `separator` between neighbours
// (none before the first or after the last). Empty parts still count as parts.
std::string join(const std::vector<std::string>& parts, std::string_view separator);

// Exercise 2. Reading left to right, the first value that has already appeared
// earlier; empty when all values are distinct.
std::optional<int> first_repeat(const std::vector<int>& values);

// Exercise 3. The score stored under `name`, or empty. Never adds an entry.
std::optional<int> find_score(const std::map<std::string, int>& scores, std::string_view name);

// Exercise 4. Erase every negative number from the caller's vector. The other
// values keep their order.
void remove_negatives(std::vector<int>& values);

// Exercise 5. The first run of non-space characters, as a view INTO `text`.
// An empty view when there is no such run. Only ' ' counts as a space.
std::string_view first_word(std::string_view text);

// Exercise 6. How many times each word occurs. Words are separated by one or
// more spaces; comparison is case-sensitive.
std::map<std::string, int> count_words(std::string_view text);
