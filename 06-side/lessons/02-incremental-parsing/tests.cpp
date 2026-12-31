#include "exercises.hpp"

#include <catch2/catch_test_macros.hpp>

#include <optional>
#include <string>
#include <string_view>
#include <vector>

using Strings = std::vector<std::string>;

TEST_CASE("parse_length accepts plain decimal up to the limit", "[ex1]") {
    CHECK(parse_length("0", 100) == std::optional<std::size_t>{0});
    CHECK(parse_length("42", 100) == std::optional<std::size_t>{42});
    CHECK(parse_length("100", 100) == std::optional<std::size_t>{100});
    CHECK_FALSE(parse_length("101", 100).has_value());
}

TEST_CASE("parse_length rejects everything else", "[ex1]") {
    for (const char* bad : {"", "-1", "+1", " 1", "1 ", "12x", "0x10", "99999999999999999999999"}) {
        CAPTURE(bad);
        CHECK_FALSE(parse_length(bad, static_cast<std::size_t>(-1)).has_value());
    }
}

TEST_CASE("LineBuffer joins chunks and splits lines", "[ex2]") {
    LineBuffer buf(16);
    buf.feed("he");
    CHECK_FALSE(buf.next_line().has_value());
    buf.feed("llo\n\nwor");
    CHECK(buf.next_line() == std::optional<std::string>{"hello"});
    CHECK(buf.next_line() == std::optional<std::string>{""});
    CHECK_FALSE(buf.next_line().has_value());
    buf.feed("ld\n");
    CHECK(buf.next_line() == std::optional<std::string>{"world"});
    CHECK_FALSE(buf.overflowed());
}

TEST_CASE("LineBuffer caps the line length", "[ex2]") {
    LineBuffer buf(4);
    buf.feed("abcd");
    CHECK_FALSE(buf.overflowed());
    buf.feed("\nok\nabc");
    CHECK_FALSE(buf.overflowed());
    buf.feed("de");  // fifth byte, still no newline
    CHECK(buf.overflowed());
    buf.feed("\nmore\n");
    CHECK(buf.overflowed());
    CHECK(buf.next_line() == std::optional<std::string>{"abcd"});
    CHECK(buf.next_line() == std::optional<std::string>{"ok"});
    CHECK_FALSE(buf.next_line().has_value());

    LineBuffer whole(4);
    whole.feed("toolong\n");
    CHECK(whole.overflowed());
    CHECK_FALSE(whole.next_line().has_value());
}

TEST_CASE("FrameParser handles every split point", "[ex3]") {
    const std::string wire("6\nab\nc\0d", 8);
    const std::string expected("ab\nc\0d", 6);
    for (std::size_t cut = 0; cut <= wire.size(); ++cut) {
        CAPTURE(cut);
        FrameParser p(64);
        CHECK(p.feed(std::string_view(wire).substr(0, cut)) == cut);
        CHECK((p.state() == ParseState::done) == (cut == wire.size()));
        CHECK(p.feed(std::string_view(wire).substr(cut)) == wire.size() - cut);
        REQUIRE(p.state() == ParseState::done);
        CHECK(p.payload() == expected);
        CHECK(p.error() == ParseError::none);
    }
}

TEST_CASE("FrameParser stops at the end of its frame", "[ex3]") {
    FrameParser p(64);
    CHECK(p.state() == ParseState::header);
    CHECK(p.feed("3\nabc2\nhi") == 5);
    CHECK(p.payload() == "abc");
    CHECK(p.feed("2\nhi") == 0);
    p.reset();
    CHECK(p.state() == ParseState::header);
    CHECK(p.feed("0\nrest") == 2);
    CHECK(p.state() == ParseState::done);
    CHECK(p.payload().empty());
}

TEST_CASE("FrameParser rejects bad and oversized lengths early", "[ex3]") {
    for (const char* bad : {"x", "1x", "-", "\n", "123456789"}) {
        CAPTURE(bad);
        FrameParser p(64);
        p.feed(bad);
        CHECK(p.state() == ParseState::failed);
        CHECK(p.error() == ParseError::bad_length);
        CHECK(p.feed("1\na") == 0);
    }
    FrameParser big(64);
    big.feed("65");
    CHECK(big.state() == ParseState::header);
    big.feed("\n");  // no payload byte has arrived yet
    CHECK(big.state() == ParseState::failed);
    CHECK(big.error() == ParseError::too_large);

    FrameParser edge(64);
    edge.feed("64\n");
    CHECK(edge.state() == ParseState::payload);
}

TEST_CASE("drain returns every completed frame", "[ex4]") {
    FrameParser p(64);
    CHECK(drain(p, "3\nabc2\nhi0\n4\nwx") == Strings{"abc", "hi", ""});
    CHECK(drain(p, "y").empty());
    CHECK(drain(p, "z1\n!") == Strings{"wxyz", "!"});
    CHECK(drain(p, "1\nq?9") == Strings{"q"});
    CHECK(p.state() == ParseState::failed);
    CHECK(drain(p, "1\na").empty());
}
