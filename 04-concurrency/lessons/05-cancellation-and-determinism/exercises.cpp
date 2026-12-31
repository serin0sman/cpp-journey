#include "exercises.hpp"

std::vector<int> roll_dice([[maybe_unused]] std::uint32_t master_seed,
                           [[maybe_unused]] std::uint32_t player,
                           [[maybe_unused]] std::size_t count) {
    // YOUR TASK:
    throw std::logic_error("TODO: roll_dice");
}

std::size_t process_until_stopped([[maybe_unused]] std::stop_token stop,
                                  [[maybe_unused]] const std::vector<int>& items,
                                  [[maybe_unused]] const std::function<void(int)>& visit) {
    // YOUR TASK:
    throw std::logic_error("TODO: process_until_stopped");
}

void Answer::set([[maybe_unused]] int value) {
    // YOUR TASK:
    throw std::logic_error("TODO: Answer::set");
}

std::optional<int> Answer::wait([[maybe_unused]] std::stop_token stop) {
    // YOUR TASK:
    throw std::logic_error("TODO: Answer::wait");
}

std::size_t Answer::waiting() const {
    // YOUR TASK:
    throw std::logic_error("TODO: Answer::waiting");
}

std::vector<int> allowed_cpus() {
    // YOUR TASK:
    throw std::logic_error("TODO: allowed_cpus");
}

bool pin_this_thread([[maybe_unused]] int cpu) {
    // YOUR TASK:
    throw std::logic_error("TODO: pin_this_thread");
}
