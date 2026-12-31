#include "exercises.hpp"

// YOUR TASK: (exercise 1) these bodies are placeholders.
Fd::Fd([[maybe_unused]] int fd) noexcept {}
Fd::Fd([[maybe_unused]] Fd&& other) noexcept {}
Fd& Fd::operator=([[maybe_unused]] Fd&& other) noexcept { return *this; }
Fd::~Fd() {}
int Fd::get() const noexcept { return -1; }
int Fd::release() noexcept { return -1; }
void Fd::reset([[maybe_unused]] int fd) noexcept {}

// YOUR TASK: (exercise 2)
std::pair<Fd, Fd> make_pipe() { throw std::logic_error("TODO: make_pipe"); }

void write_all([[maybe_unused]] int fd, [[maybe_unused]] std::string_view data) {
    throw std::logic_error("TODO: write_all");
}

std::string read_all([[maybe_unused]] int fd) { throw std::logic_error("TODO: read_all"); }

// Exercise 3 is a template, so it lives in exercises.hpp.

// YOUR TASK: (exercise 4)
Drained drain([[maybe_unused]] std::span<const int> fds,
              [[maybe_unused]] std::chrono::milliseconds timeout) {
    throw std::logic_error("TODO: drain");
}

// YOUR TASK: (exercise 5)
ChildResult stop_child([[maybe_unused]] pid_t pid,
                       [[maybe_unused]] std::chrono::milliseconds grace) {
    throw std::logic_error("TODO: stop_child");
}

// YOUR TASK: (exercise 6)
PipelineResult pipeline([[maybe_unused]] const std::vector<std::string>& first,
                        [[maybe_unused]] const std::vector<std::string>& second) {
    throw std::logic_error("TODO: pipeline");
}
