#pragma once
// Exercises 5 and 6: a tiny binary frame format.
//
//   [ n : 1 byte ][ payload : n bytes ][ checksum : 1 byte ]
//
// checksum = (sum of the payload bytes) modulo 256.

#include <cstdint>
#include <optional>
#include <span>
#include <string>

// Exercise 6. The payload if `bytes` is exactly one well-formed frame, otherwise
// std::nullopt. Must be safe for ANY input, including none.
std::optional<std::string> decode_frame(std::span<const std::uint8_t> bytes);
