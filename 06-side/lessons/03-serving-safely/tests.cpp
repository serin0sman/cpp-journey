#include "exercises.hpp"

#include <catch2/catch_test_macros.hpp>

#include <fcntl.h>
#include <sys/socket.h>

#include <cstdlib>

namespace fs = std::filesystem;
using namespace std::chrono_literals;

namespace {

// A fresh temporary folder holding box/, a secret next to it and some symlinks.
struct Playground {
    fs::path top;
    fs::path box;

    Playground() {
        std::string pattern = (fs::temp_directory_path() / "lesson0603-XXXXXX").string();
        REQUIRE(::mkdtemp(pattern.data()) != nullptr);
        top = pattern;
        box = top / "box";
        fs::create_directories(box / "sub");
        fs::create_directories(top / "box-private");
        write(box / "a.txt", std::string("line 1\nline\0 2\n", 15));
        write(top / "secret.txt", "secret");
        write(top / "box-private" / "key", "key");
        fs::create_symlink("a.txt", box / "alias");
        fs::create_symlink("../secret.txt", box / "escape");
        fs::create_symlink(top / "box-private" / "key", box / "sneaky");
        fs::create_symlink("nowhere", box / "dangling");
    }
    ~Playground() {
        std::error_code ec;
        fs::remove_all(top, ec);
    }
    Playground(const Playground&) = delete;
    Playground& operator=(const Playground&) = delete;

    static void write(const fs::path& p, const std::string& text) {
        std::ofstream(p, std::ios::binary) << text;
    }
};

// ends[0] and ends[1] are connected; both are closed at the end of the test.
struct Pair {
    int ends[2] = {-1, -1};
    Pair() { REQUIRE(::socketpair(AF_UNIX, SOCK_STREAM, 0, ends) == 0); }
    ~Pair() {
        close_end(0);
        close_end(1);
    }
    Pair(const Pair&) = delete;
    Pair& operator=(const Pair&) = delete;
    void close_end(int i) {
        if (ends[i] >= 0) {
            ::close(ends[i]);
            ends[i] = -1;
        }
    }
    void send(std::string_view text) const {
        REQUIRE(::send(ends[1], text.data(), text.size(), 0) == static_cast<ssize_t>(text.size()));
    }
};

}  // namespace

TEST_CASE("is_plain_name accepts single names only", "[ex1]") {
    CHECK(is_plain_name("a.txt"));
    CHECK(is_plain_name(".hidden"));
    CHECK(is_plain_name("..."));
    CHECK_FALSE(is_plain_name(""));
    CHECK_FALSE(is_plain_name("."));
    CHECK_FALSE(is_plain_name(".."));
    CHECK_FALSE(is_plain_name("a/b"));
    CHECK_FALSE(is_plain_name("/etc"));
    CHECK_FALSE(is_plain_name(std::string_view("a\0b", 3)));
}

TEST_CASE("read_note reads files in the box", "[ex2]") {
    const Playground pg;
    const std::string expected("line 1\nline\0 2\n", 15);
    CHECK(read_note(pg.box, "a.txt") == std::optional<std::string>{expected});
    CHECK(read_note(pg.box, "alias") == std::optional<std::string>{expected});
    CHECK(read_note(pg.box / ".." / "box", "a.txt") == std::optional<std::string>{expected});
    CHECK_FALSE(read_note(pg.box, "missing").has_value());
    CHECK_FALSE(read_note(pg.box, "dangling").has_value());
    CHECK_FALSE(read_note(pg.box, "sub").has_value());
}

TEST_CASE("read_note never leaves the box", "[ex2]") {
    const Playground pg;
    const std::string absolute = (pg.top / "secret.txt").string();
    CHECK_FALSE(read_note(pg.box, "../secret.txt").has_value());
    CHECK_FALSE(read_note(pg.box, absolute).has_value());
    CHECK_FALSE(read_note(pg.box, "escape").has_value());
    CHECK_FALSE(read_note(pg.box, "sneaky").has_value());
}

TEST_CASE("wait_for reports data, stop and timeout", "[ex3]") {
    const Pair data;
    const Pair stop;
    CHECK(wait_for(data.ends[0], stop.ends[0], 20ms) == Wake::timeout);
    data.send("x");
    CHECK(wait_for(data.ends[0], stop.ends[0], 1000ms) == Wake::data);
    stop.send("!");
    CHECK(wait_for(data.ends[0], stop.ends[0], 1000ms) == Wake::stop);
}

TEST_CASE("wait_for treats end of stream as readable", "[ex3]") {
    Pair data;
    const Pair stop;
    data.close_end(1);
    CHECK(wait_for(data.ends[0], stop.ends[0], 1000ms) == Wake::data);
}

TEST_CASE("notify_on turns a signal into a byte", "[ex4]") {
    const Pair pipe;
    REQUIRE(::fcntl(pipe.ends[0], F_SETFL, O_NONBLOCK) == 0);
    notify_on(SIGUSR1, pipe.ends[1]);
    char buf[8];
    CHECK(::read(pipe.ends[0], buf, sizeof buf) == -1);  // nothing yet
    REQUIRE(std::raise(SIGUSR1) == 0);
    CHECK(::read(pipe.ends[0], buf, sizeof buf) == 1);
    REQUIRE(std::raise(SIGUSR1) == 0);  // the handler stays installed
    CHECK(::read(pipe.ends[0], buf, sizeof buf) == 1);
    CHECK_THROWS_AS(notify_on(SIGKILL, pipe.ends[1]), std::system_error);
}

TEST_CASE("pump collects until the stream closes", "[ex5]") {
    Pair data;
    const Pair stop;
    const std::string big(10000, 'z');
    data.send(big);
    data.close_end(1);
    std::string out = ">";
    CHECK(pump(data.ends[0], stop.ends[0], 1000ms, out) == PumpEnd::closed);
    CHECK(out == ">" + big);
}

TEST_CASE("pump ends on stop and on silence", "[ex5]") {
    const Pair data;
    const Pair stop;
    std::string out;
    data.send("abc");
    CHECK(pump(data.ends[0], stop.ends[0], 30ms, out) == PumpEnd::idle);
    CHECK(out == "abc");
    data.send("def");
    stop.send("!");
    CHECK(pump(data.ends[0], stop.ends[0], 1000ms, out) == PumpEnd::stopped);
    CHECK(out == "abc");
}
