#include "exercises.hpp"

// Put the parameter names back as you write each function.

Columns to_columns(std::span<const Reading> /*rows*/) {
    // YOUR TASK:
    throw std::logic_error("TODO: to_columns");
}

std::vector<Reading> to_rows(const Columns& /*columns*/) {
    // YOUR TASK:
    throw std::logic_error("TODO: to_rows");
}

std::string format_double(double /*value*/) {
    // YOUR TASK:
    throw std::logic_error("TODO: format_double");
}

CsvError::CsvError(std::size_t /*line*/, const std::string& message) : std::runtime_error(message) {
    // YOUR TASK: remember the line
}

std::size_t CsvError::line() const noexcept {
    // YOUR TASK:
    return 0;
}

void write_csv(std::ostream& /*out*/, const Columns& /*columns*/) {
    // YOUR TASK:
    throw std::logic_error("TODO: write_csv");
}

Columns read_csv(std::istream& /*in*/) {
    // YOUR TASK:
    throw std::logic_error("TODO: read_csv");
}

void write_manifest(std::ostream& /*out*/, const Manifest& /*manifest*/) {
    // YOUR TASK:
    throw std::logic_error("TODO: write_manifest");
}

Manifest read_manifest(std::istream& /*in*/) {
    // YOUR TASK:
    throw std::logic_error("TODO: read_manifest");
}

std::vector<double> noise(std::uint64_t /*seed*/, std::size_t /*count*/) {
    // YOUR TASK:
    throw std::logic_error("TODO: noise");
}

std::vector<double> noise_from_manifest(const Manifest& /*manifest*/) {
    // YOUR TASK:
    throw std::logic_error("TODO: noise_from_manifest");
}
