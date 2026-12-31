#include "frame.hpp"

#include <cstddef>

// YOUR TASK: (exercise 6) this decoder believes whatever the input says.
// Write the fuzz target first and let the fuzzer show you how it fails.
std::optional<std::string> decode_frame(std::span<const std::uint8_t> bytes) {
    const std::uint8_t* cursor = bytes.data();
    const std::size_t length = *cursor++;

    std::string payload;
    unsigned sum = 0;
    for (std::size_t i = 0; i < length; ++i) {
        payload.push_back(static_cast<char>(*cursor));
        sum += *cursor++;
    }

    if (*cursor != sum % 256U) {
        return std::nullopt;
    }
    return payload;
}
