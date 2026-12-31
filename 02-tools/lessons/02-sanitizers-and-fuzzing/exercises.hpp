#pragma once
// Lesson 02 (module 02): sanitizers and fuzzing.
// Exercises 1-4 are code that is already written and broken. The comments are the
// contract; fix the code in exercises.cpp (and a declaration here if needed).

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

// Exercise 1. Sum of the last `count` of the `size` values at `data`.
// If `count` exceeds `size`, the sum of all of them.
long sum_last(const int* data, std::size_t size, std::size_t count);

// Exercise 2a. The text after the last '.' of `path` (empty if there is no dot),
// as a view into the caller's string.
std::string_view file_suffix(std::string path);

// Exercise 2b. Appends names[0] + tag to `names` and returns the original first
// name. `names` must not be empty.
std::string duplicate_first(std::vector<std::string>& names, const std::string& tag);

// Exercise 3. Holds up to `capacity` values. A copy is an independent snapshot.
class SampleLog {
public:
    explicit SampleLog(std::size_t capacity);
    bool add(int value);            // false (and no change) when full
    std::size_t size() const;
    int at(std::size_t i) const;    // throws std::out_of_range if i >= size()

private:
    // YOUR TASK: (exercise 3) choose members that manage themselves.
    int* data_;
    std::size_t capacity_;
    std::size_t size_ = 0;
};

// Exercise 4. Size in bytes of `records` records of `record_size` bytes each.
// Both arguments are non-negative.
std::int64_t total_bytes(std::int32_t records, std::int32_t record_size);
