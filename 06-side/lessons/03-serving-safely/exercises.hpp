#pragma once
// Lesson 03: serving safely. Everything here is edited in this file.

#include <poll.h>
#include <unistd.h>

#include <cerrno>
#include <chrono>
#include <csignal>
#include <filesystem>
#include <fstream>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>

// ---------------------------------------------------------------------------
// Exercise 1. A plain name is a single file name: not empty, not "." or "..",
// with no '/' and no '\0' in it.
// ---------------------------------------------------------------------------
inline bool is_plain_name(std::string_view name) {
    (void)name;  // YOUR TASK
    throw std::logic_error("TODO: is_plain_name");
}

// ---------------------------------------------------------------------------
// Exercise 2. Return the bytes of the file `name` in the folder `box`, or an
// empty optional when: the name is not plain, there is no such file, it is not a
// regular file, or it really lives outside `box` (a symlink can do that). A
// symlink to a file inside the box is fine. Never throw for these cases.
// `box` may be spelled indirectly (for example "x/../box"): compare real paths.
// ---------------------------------------------------------------------------
inline std::optional<std::string> read_note(const std::filesystem::path& box, std::string_view name) {
    (void)box;  // YOUR TASK
    (void)name;
    throw std::logic_error("TODO: read_note");
}

// ---------------------------------------------------------------------------
// Exercise 3. Wait at most `timeout` until one of the descriptors can be read
// without blocking (end of stream counts). If both can, report `stop`. Try again
// if a signal interrupts the wait; `timeout` limits the whole call, retries
// included. Throw std::system_error on other failures.
// ---------------------------------------------------------------------------
enum class Wake { data, stop, timeout };

inline Wake wait_for(int data_fd, int stop_fd, std::chrono::milliseconds timeout) {
    (void)data_fd;  // YOUR TASK
    (void)stop_fd;
    (void)timeout;
    throw std::logic_error("TODO: wait_for");
}

// ---------------------------------------------------------------------------
// Exercise 4. After notify_on(signum, fd), each arrival of `signum` writes one
// byte to `fd` and does nothing else (errno must survive the handler). Throw
// std::system_error if the handler cannot be installed. A handler gets only the
// signal number, so think about where `fd` has to live.
// ---------------------------------------------------------------------------
inline void notify_on(int signum, int fd) {
    (void)signum;  // YOUR TASK (the handler goes above this function)
    (void)fd;
    throw std::logic_error("TODO: notify_on");
}

// ---------------------------------------------------------------------------
// Exercise 5. Append everything that arrives on `data_fd` to `out` until:
//   closed  the other side ended the stream
//   stopped stop_fd became readable (wins over pending data)
//   idle    nothing arrived for `idle_limit`
// ---------------------------------------------------------------------------
enum class PumpEnd { closed, stopped, idle };

inline PumpEnd pump(int data_fd, int stop_fd, std::chrono::milliseconds idle_limit, std::string& out) {
    (void)data_fd;  // YOUR TASK
    (void)stop_fd;
    (void)idle_limit;
    (void)out;
    throw std::logic_error("TODO: pump");
}
