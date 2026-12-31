#include "exercises.hpp"

#include <catch2/catch_test_macros.hpp>

#include <fcntl.h>

#include <algorithm>
#include <cstring>
#include <type_traits>
#include <utility>

namespace {

bool is_open(int fd) { return ::fcntl(fd, F_GETFD) != -1; }

// Two connected local sockets, as raw numbers.
std::pair<int, int> raw_pair() {
    int fds[2] = {-1, -1};
    REQUIRE(::socketpair(AF_UNIX, SOCK_STREAM, 0, fds) == 0);
    return {fds[0], fds[1]};
}

sockaddr_in loopback(std::uint16_t port) {
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_port = htons(port);
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    return a;
}

std::string read_to_end(int fd) {
    std::string all;
    char buf[256];
    for (ssize_t n = 0; (n = ::recv(fd, buf, sizeof buf, 0)) > 0;) {
        all.append(buf, static_cast<std::size_t>(n));
    }
    return all;
}

}  // namespace

TEST_CASE("Fd closes its descriptor when it dies", "[ex1]") {
    const auto [a, b] = raw_pair();
    {
        const Fd first(a);
        const Fd second(b);
        CHECK(first.get() == a);
        CHECK(is_open(a));
    }
    CHECK_FALSE(is_open(a));
    CHECK_FALSE(is_open(b));
    CHECK(Fd{}.get() == -1);
}

TEST_CASE("Fd moves ownership and cannot be copied", "[ex1]") {
    CHECK_FALSE(std::is_copy_constructible_v<Fd>);
    CHECK_FALSE(std::is_copy_assignable_v<Fd>);
    const auto [a, b] = raw_pair();
    {
        Fd first(a);
        Fd second(std::move(first));
        CHECK(first.get() == -1);
        CHECK(second.get() == a);
        Fd third(b);
        third = std::move(second);
        CHECK_FALSE(is_open(b));  // what third owned before
        CHECK(is_open(a));
        CHECK(third.get() == a);
        CHECK(second.get() == -1);
    }
    CHECK_FALSE(is_open(a));
}

TEST_CASE("Fd::release hands the descriptor back without closing", "[ex1]") {
    const auto [a, b] = raw_pair();
    {
        Fd first(a);
        CHECK(first.release() == a);
        CHECK(first.get() == -1);
    }
    CHECK(is_open(a));
    ::close(a);
    ::close(b);
}

TEST_CASE("classify sorts errno values", "[ex2]") {
    CHECK(classify(EINTR) == IoAction::retry);
    CHECK(classify(EAGAIN) == IoAction::wait);
    CHECK(classify(EWOULDBLOCK) == IoAction::wait);
    CHECK(classify(EPIPE) == IoAction::peer_gone);
    CHECK(classify(ECONNRESET) == IoAction::peer_gone);
    CHECK(classify(EBADF) == IoAction::fatal);
    CHECK(classify(EINVAL) == IoAction::fatal);
}

TEST_CASE("write_all copes with short writes and interruptions", "[ex3]") {
    const std::string data = "the quick brown fox jumps over the lazy dog";
    std::string got;
    int calls = 0;
    const bool ok = write_all(data, [&](const char* p, std::size_t size) -> ssize_t {
        if (++calls % 2 == 1) {
            errno = EINTR;
            return -1;
        }
        const std::size_t take = std::min<std::size_t>(size, 3);
        got.append(p, take);
        return static_cast<ssize_t>(take);
    });
    CHECK(ok);
    CHECK(got == data);
}

TEST_CASE("write_all gives up when the peer is gone", "[ex3]") {
    int calls = 0;
    const bool ok = write_all("abcdef", [&](const char*, std::size_t) -> ssize_t {
        if (++calls == 1) {
            return 2;
        }
        errno = EPIPE;
        return calls < 10 ? -1 : 100;  // the cap only stops a runaway loop
    });
    CHECK_FALSE(ok);
    CHECK(calls == 2);
}

TEST_CASE("write_all handles no data and no progress", "[ex3]") {
    CHECK(write_all("", [](const char*, std::size_t) -> ssize_t { return 0; }));
    int calls = 0;
    const bool ok = write_all("abc", [&](const char*, std::size_t) -> ssize_t {
        errno = EPIPE;
        return ++calls < 100 ? 0 : -1;  // the cap only stops a runaway loop
    });
    CHECK_FALSE(ok);
    CHECK(calls < 100);
}

TEST_CASE("read_exact assembles short reads and leaves the rest", "[ex4]") {
    const std::string stream("hel\0loNEXT", 10);
    std::size_t pos = 0;
    int calls = 0;
    bool asked_too_much = false;
    const auto got = read_exact(6, [&](char* out, std::size_t capacity) -> ssize_t {
        if (++calls % 2 == 1) {
            errno = EINTR;
            return -1;
        }
        asked_too_much = asked_too_much || capacity > 6 - pos;
        const std::size_t give = std::min({capacity, std::size_t{4}, stream.size() - pos});
        std::memcpy(out, stream.data() + pos, give);
        pos += give;
        return static_cast<ssize_t>(give);
    });
    REQUIRE(got.has_value());
    CHECK(*got == std::string("hel\0lo", 6));
    CHECK_FALSE(asked_too_much);
    CHECK(pos == 6);
}

TEST_CASE("read_exact reports early end of stream and errors", "[ex4]") {
    int calls = 0;
    const auto short_stream = read_exact(8, [&](char* out, std::size_t) -> ssize_t {
        if (++calls == 1) {
            out[0] = 'x';
            return 1;
        }
        return 0;
    });
    CHECK_FALSE(short_stream.has_value());
    const auto reset = read_exact(8, [](char*, std::size_t) -> ssize_t {
        errno = ECONNRESET;
        return -1;
    });
    CHECK_FALSE(reset.has_value());
}

TEST_CASE("listen_loopback makes a reusable listener on 127.0.0.1", "[ex5]") {
    const Listener l = listen_loopback();
    CHECK(l.port != 0);

    int value = 0;
    socklen_t len = sizeof value;
    REQUIRE(::getsockopt(l.fd.get(), SOL_SOCKET, SO_ACCEPTCONN, &value, &len) == 0);
    CHECK(value != 0);
    REQUIRE(::getsockopt(l.fd.get(), SOL_SOCKET, SO_REUSEADDR, &value, &len) == 0);
    CHECK(value != 0);

    sockaddr_in bound{};
    socklen_t size = sizeof bound;
    REQUIRE(::getsockname(l.fd.get(), reinterpret_cast<sockaddr*>(&bound), &size) == 0);
    CHECK(ntohl(bound.sin_addr.s_addr) == INADDR_LOOPBACK);
    CHECK(ntohs(bound.sin_port) == l.port);
}

TEST_CASE("accept_one and shout answer a TCP client", "[ex5][ex6]") {
    const Listener l = listen_loopback();
    const Fd client(::socket(AF_INET, SOCK_STREAM, 0));
    const sockaddr_in addr = loopback(l.port);
    REQUIRE(::connect(client.get(), reinterpret_cast<const sockaddr*>(&addr), sizeof addr) == 0);
    REQUIRE(::send(client.get(), "Hello, 42!", 10, MSG_NOSIGNAL) == 10);
    REQUIRE(::shutdown(client.get(), SHUT_WR) == 0);
    {
        const Fd conn = accept_one(l.fd.get());
        CHECK(shout(conn.get()));
        CHECK(is_open(conn.get()));
    }
    CHECK(read_to_end(client.get()) == "HELLO, 42!");
}

TEST_CASE("accept_one throws on a bad descriptor", "[ex5]") {
    CHECK_THROWS_AS(accept_one(-1), std::system_error);
}

TEST_CASE("shout survives a peer that has already left", "[ex6]") {
    const auto [a, b] = raw_pair();
    REQUIRE(::send(a, "bye", 3, MSG_NOSIGNAL) == 3);
    ::close(a);
    CHECK_FALSE(shout(b));  // SIGPIPE here would end the test program
    ::close(b);
}
