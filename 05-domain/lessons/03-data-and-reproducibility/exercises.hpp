#pragma once
// Lesson 03: data and reproducibility. Define these in exercises.cpp.

#include <cstddef>
#include <cstdint>
#include <istream>
#include <map>
#include <ostream>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

struct Reading {
    int sensor{0};
    double time{0.0};
    double value{0.0};
};

struct Columns {
    std::vector<int> sensor;
    std::vector<double> time;
    std::vector<double> value;
};

// Exercise 1. Convert between the two layouts, keeping the order. to_rows
// throws std::invalid_argument if the three columns differ in length.
Columns to_columns(std::span<const Reading> rows);
std::vector<Reading> to_rows(const Columns& columns);

// Exercise 2. Text that std::from_chars turns back into exactly `value`
// (finite values only).
std::string format_double(double value);

// Exercise 3. CSV: the header line "sensor,time,value", then one line per
// reading, each ending in '\n'. Doubles must survive the round trip exactly.
// read_csv throws CsvError with the 1-based line number for a wrong header, a
// line without exactly three fields, or a field that is not entirely a number.
class CsvError : public std::runtime_error {
public:
    CsvError(std::size_t line, const std::string& message);
    std::size_t line() const noexcept;

private:
    // YOUR TASK: data member
};

void write_csv(std::ostream& out, const Columns& columns);  // equal lengths assumed
Columns read_csv(std::istream& in);

// Exercise 4. One "key=value" per line, written in key order. Reading skips
// empty lines and lines starting with '#', and splits at the first '='. It
// throws std::invalid_argument for a line without '=', an empty key, or a
// repeated key.
using Manifest = std::map<std::string, std::string>;

void write_manifest(std::ostream& out, const Manifest& manifest);
Manifest read_manifest(std::istream& in);

// Exercise 5. `count` pseudo-random values in [-1, 1). The same seed always
// gives the same values, and a longer run starts with the shorter one.
std::vector<double> noise(std::uint64_t seed, std::size_t count);

// noise() with the arguments taken from the keys "seed" and "count". Throws
// std::invalid_argument if either is missing or not entirely a non-negative
// integer.
std::vector<double> noise_from_manifest(const Manifest& manifest);
