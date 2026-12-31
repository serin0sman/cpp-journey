#pragma once
// Lesson 05 (module 02): processes and file descriptors (Linux / POSIX).

#include <sys/types.h>

#include <chrono>
#include <cstddef>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// Exercise 1. Owns at most one file descriptor and closes it. Move-only.
class Fd {
public:
    Fd() noexcept = default;
    explicit Fd(int fd) noexcept;
    Fd(const Fd&) = delete;
    Fd& operator=(const Fd&) = delete;
    Fd(Fd&& other) noexcept;
    Fd& operator=(Fd&& other) noexcept;
    ~Fd();

    int get() const noexcept;       // -1 when empty
    int release() noexcept;         // gives up ownership, returns the descriptor
    void reset(int fd = -1) noexcept;  // closes the old one, owns `fd`

private:
    int fd_ = -1;
};

// Exercise 2. All three throw std::system_error when the system call fails.
// make_pipe returns {read end, write end}, both closed automatically on exec.
std::pair<Fd, Fd> make_pipe();
void write_all(int fd, std::string_view data);  // every byte
std::string read_all(int fd);                   // until end of file

// How a child process ended: `value` is the exit status or the signal number.
struct ChildResult {
    enum class Kind { exited, signaled };
    Kind kind = Kind::exited;
    int value = 0;
    bool operator==(const ChildResult&) const = default;
};

// Exercise 3. Runs body() in a forked child, waits, reports how it ended.
// The child's exit status is what body() returns, or 70 if body() throws.
// The child never returns from this function.
template <typename Body>
ChildResult run_in_child([[maybe_unused]] Body body) {
    // YOUR TASK: (exercise 3)
    throw std::logic_error("TODO: run_in_child");
}

// Exercise 4. Collects what arrives on several pipe read ends at the same time,
// until every one has reached end of file or `timeout` has passed (counted from
// the call: new data does not restart it). A writer that fills one pipe while you
// wait on another must not get stuck. Does not close the descriptors.
struct Drained {
    std::vector<std::string> text;  // one per descriptor, in the same order
    bool timed_out = false;         // some descriptor had not reached end of file
};
Drained drain(std::span<const int> fds, std::chrono::milliseconds timeout);

// Exercise 5. Ask the child to stop (SIGTERM). If it is still running after
// `grace`, kill it (SIGKILL). Reaps it and reports how it ended.
ChildResult stop_child(pid_t pid, std::chrono::milliseconds grace);

// Exercise 6. `first | second` without a shell. Each vector is a program name
// (searched in PATH) and its arguments, and is not empty. A status is the exit
// status, 128 + N after signal N, or 127 if the program could not be executed.
// Leaves no open descriptors or unreaped children behind.
struct PipelineResult {
    int first_status = 0;
    int second_status = 0;
    std::string output;  // standard output of `second`
};
PipelineResult pipeline(const std::vector<std::string>& first,
                        const std::vector<std::string>& second);
