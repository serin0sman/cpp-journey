#pragma once
// Lesson 01: sockets. Everything here is edited in this file.

#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>  // ssize_t
#include <unistd.h>

#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>

// ---------------------------------------------------------------------------
// Exercise 1. An Fd owns at most one file descriptor and closes it when it dies.
//   - Fd{} owns nothing; get() is then -1
//   - Fd(n) takes ownership of descriptor n (n may be -1: owns nothing)
//   - moving hands the descriptor over and leaves the source owning nothing
//   - move assignment closes what the target owned before
//   - release() gives the number back to the caller WITHOUT closing it
//   - copying must not compile
// ---------------------------------------------------------------------------
class Fd {
public:
    // YOUR TASK: all of the members below, and the data member they need.
    Fd() noexcept = default;
    explicit Fd(int fd) {
        (void)fd;
        throw std::logic_error("TODO: Fd::Fd");
    }
    ~Fd() {
        // TODO
    }
    Fd(Fd&& other) noexcept {
        (void)other;  // TODO
    }
    Fd& operator=(Fd&& other) noexcept {
        (void)other;  // TODO
        return *this;
    }
    int get() const { throw std::logic_error("TODO: Fd::get"); }
    int release() { throw std::logic_error("TODO: Fd::release"); }
};

// ---------------------------------------------------------------------------
// Exercise 2. What should the caller do after a call failed with this errno?
//   retry      EINTR
//   wait       EAGAIN, EWOULDBLOCK
//   peer_gone  EPIPE, ECONNRESET
//   fatal      everything else
// ---------------------------------------------------------------------------
enum class IoAction { retry, wait, peer_gone, fatal };

inline IoAction classify(int error_number) {
    (void)error_number;  // YOUR TASK
    throw std::logic_error("TODO: classify");
}

// ---------------------------------------------------------------------------
// Exercise 3. `send(const char* data, std::size_t size)` behaves like ::send: it
// returns how many bytes it took (possibly fewer than size), or -1 with errno set.
// Return true once every byte of `data` was taken, each exactly once and in order
// (empty `data` is already done). On a `retry` error call again; on any other
// error return false. A return of 0 while bytes remain is no progress: give up
// and return false rather than looping forever.
// ---------------------------------------------------------------------------
template <class Send>
bool write_all(std::string_view data, Send send) {
    (void)data;  // YOUR TASK
    (void)send;
    throw std::logic_error("TODO: write_all");
}

// ---------------------------------------------------------------------------
// Exercise 4. `recv(char* out, std::size_t capacity)` behaves like ::recv: it
// returns how many bytes it stored, 0 at end of stream, or -1 with errno set.
// Return exactly n bytes. Return an empty optional if the stream ends first or
// on any error other than `retry`. Never ask for more bytes than you still need:
// the rest belongs to the next message.
// ---------------------------------------------------------------------------
template <class Recv>
std::optional<std::string> read_exact(std::size_t n, Recv recv) {
    (void)n;  // YOUR TASK
    (void)recv;
    throw std::logic_error("TODO: read_exact");
}

// ---------------------------------------------------------------------------
// Exercise 5. A TCP listener on 127.0.0.1, on a port the kernel picks, with
// SO_REUSEADDR set. Report the port in host byte order (getsockname tells you).
// Throw std::system_error if a system call fails.
// ---------------------------------------------------------------------------
struct Listener {
    Fd fd;
    std::uint16_t port = 0;
};

inline Listener listen_loopback() {
    // YOUR TASK
    throw std::logic_error("TODO: listen_loopback");
}

// Wait for the next connection and return its descriptor. Try again on a `retry`
// error; throw std::system_error on any other.
inline Fd accept_one(int listener_fd) {
    (void)listener_fd;  // YOUR TASK
    throw std::logic_error("TODO: accept_one");
}

// ---------------------------------------------------------------------------
// Exercise 6. `conn_fd` is a connected stream socket. Read until the other side
// stops sending (end of stream), then send everything back with the ASCII
// letters in upper case. Return true if the whole reply was sent, false if the
// connection failed. A vanished peer must not kill the process. Do not close
// conn_fd: the caller owns it. (<cctype>: check what std::toupper accepts.)
// ---------------------------------------------------------------------------
inline bool shout(int conn_fd) {
    (void)conn_fd;  // YOUR TASK
    throw std::logic_error("TODO: shout");
}
