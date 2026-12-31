#pragma once
// Lesson 02: incremental parsing. Everything here is edited in this file.

#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

// ---------------------------------------------------------------------------
// Exercise 1. `digits` is a whole length field: one or more of 0-9 and nothing
// else (no sign, no spaces). Return its value if it is at most `max`, otherwise
// an empty optional (also when the number does not fit in std::size_t).
// ---------------------------------------------------------------------------
inline std::optional<std::size_t> parse_length(std::string_view digits, std::size_t max) {
    (void)digits;  // YOUR TASK
    (void)max;
    throw std::logic_error("TODO: parse_length");
}

// ---------------------------------------------------------------------------
// Exercise 2. Collect chunks and hand out complete lines, in order, without the
// '\n'. A line may be at most `max_line` bytes (not counting the '\n'). As soon
// as feed() has seen more than that without a '\n', overflowed() is true and
// stays true. From then on later input is ignored, but lines completed before
// the long one can still be taken with next_line().
// ---------------------------------------------------------------------------
class LineBuffer {
public:
    // YOUR TASK: the four functions and the private members.
    explicit LineBuffer(std::size_t max_line) {
        (void)max_line;
        throw std::logic_error("TODO: LineBuffer::LineBuffer");
    }
    void feed(std::string_view chunk) {
        (void)chunk;
        throw std::logic_error("TODO: LineBuffer::feed");
    }
    std::optional<std::string> next_line() { throw std::logic_error("TODO: LineBuffer::next_line"); }
    bool overflowed() const { throw std::logic_error("TODO: LineBuffer::overflowed"); }
};

// ---------------------------------------------------------------------------
// Exercise 3. One frame is: 1 to 8 decimal digits, '\n', then that many payload
// bytes (any bytes, possibly none).
//
// feed() consumes bytes from the front of `chunk` and returns how many it used.
// It stops right after the last byte of the frame; in state `done` or `failed`
// it uses nothing. (The count returned by the call that fails is not checked.)
//
// It fails with
//   bad_length  as soon as it sees a byte that is neither a digit nor the '\n',
//               a 9th digit, or a '\n' with no digits before it
//   too_large   as soon as it sees the '\n' of a length above max_payload
// ---------------------------------------------------------------------------
enum class ParseState { header, payload, done, failed };
enum class ParseError { none, bad_length, too_large };

class FrameParser {
public:
    // YOUR TASK: the functions below and the private members.
    explicit FrameParser(std::size_t max_payload) {
        (void)max_payload;
        throw std::logic_error("TODO: FrameParser::FrameParser");
    }
    std::size_t feed(std::string_view chunk) {
        (void)chunk;
        throw std::logic_error("TODO: FrameParser::feed");
    }
    ParseState state() const { throw std::logic_error("TODO: FrameParser::state"); }
    ParseError error() const { throw std::logic_error("TODO: FrameParser::error"); }
    // The payload; meaningful in state `done`.
    const std::string& payload() const { throw std::logic_error("TODO: FrameParser::payload"); }
    // Forget the current frame and expect a new one.
    void reset() { throw std::logic_error("TODO: FrameParser::reset"); }
};

// ---------------------------------------------------------------------------
// Exercise 4. Give all of `chunk` to `parser` and return the payload of every
// frame completed on the way. An unfinished frame stays inside the parser for
// the next call; after a finished one the parser is reset. Stop at the first
// failure and leave the parser in state `failed`.
// ---------------------------------------------------------------------------
inline std::vector<std::string> drain(FrameParser& parser, std::string_view chunk) {
    (void)parser;  // YOUR TASK
    (void)chunk;
    throw std::logic_error("TODO: drain");
}
