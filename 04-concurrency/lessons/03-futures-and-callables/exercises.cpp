#include "exercises.hpp"

void CommandTable::add([[maybe_unused]] std::string name, [[maybe_unused]] Command command) {
    // YOUR TASK:
    throw std::logic_error("TODO: CommandTable::add");
}

std::optional<int> CommandTable::run([[maybe_unused]] std::string_view name,
                                     [[maybe_unused]] int a, [[maybe_unused]] int b) const {
    // YOUR TASK:
    throw std::logic_error("TODO: CommandTable::run");
}

std::size_t CommandTable::size() const {
    // YOUR TASK:
    throw std::logic_error("TODO: CommandTable::size");
}

void fulfil_largest([[maybe_unused]] std::promise<int> promise,
                    [[maybe_unused]] const std::vector<int>& values) {
    // YOUR TASK:
    throw std::logic_error("TODO: fulfil_largest");
}

std::vector<std::future<int>> start_each(
    [[maybe_unused]] std::vector<std::function<int()>> jobs,
    [[maybe_unused]] std::vector<std::jthread>& threads) {
    // YOUR TASK:
    throw std::logic_error("TODO: start_each");
}

void Chores::run_all() {
    // YOUR TASK:
    throw std::logic_error("TODO: Chores::run_all");
}

std::size_t Chores::pending() const {
    // YOUR TASK:
    throw std::logic_error("TODO: Chores::pending");
}
