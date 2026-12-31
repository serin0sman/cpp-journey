#pragma once
// Provided. decode_frame with a memory, so that the tests can see what your fuzz
// target passed on. Call probe_decode from the target.

#include "frame.hpp"

#include <cstddef>
#include <vector>

inline std::vector<std::uint8_t> probe_last_input;
inline std::size_t probe_calls = 0;

inline std::optional<std::string> probe_decode(std::span<const std::uint8_t> bytes) {
    probe_last_input.assign(bytes.begin(), bytes.end());
    ++probe_calls;
    return decode_frame(bytes);
}
