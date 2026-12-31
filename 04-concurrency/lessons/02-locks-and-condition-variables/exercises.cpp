#include "exercises.hpp"

// ---- Exercise 1 ----------------------------------------------------------------
void Scoreboard::add([[maybe_unused]] const std::string& player, [[maybe_unused]] int points) {
    // YOUR TASK:
    throw std::logic_error("TODO: Scoreboard::add");
}

int Scoreboard::total([[maybe_unused]] const std::string& player) const {
    // YOUR TASK:
    throw std::logic_error("TODO: Scoreboard::total");
}

std::size_t Scoreboard::players() const {
    // YOUR TASK:
    throw std::logic_error("TODO: Scoreboard::players");
}

// ---- Exercise 2 ----------------------------------------------------------------
bool transfer([[maybe_unused]] Account& from, [[maybe_unused]] Account& to,
              [[maybe_unused]] long long amount) {
    // YOUR TASK:
    throw std::logic_error("TODO: transfer");
}

long long combined_balance([[maybe_unused]] Account& a, [[maybe_unused]] Account& b) {
    // YOUR TASK:
    throw std::logic_error("TODO: combined_balance");
}

// ---- Exercise 3 ----------------------------------------------------------------
void Gate::wait() {
    // YOUR TASK:
    throw std::logic_error("TODO: Gate::wait");
}

void Gate::open() {
    // YOUR TASK:
    throw std::logic_error("TODO: Gate::open");
}

bool Gate::is_open() const {
    // YOUR TASK:
    throw std::logic_error("TODO: Gate::is_open");
}

std::size_t Gate::waiting() const {
    // YOUR TASK:
    throw std::logic_error("TODO: Gate::waiting");
}

// ---- Exercise 4 ----------------------------------------------------------------
Budget::Budget([[maybe_unused]] std::size_t units) {
    // YOUR TASK:
    throw std::logic_error("TODO: Budget");
}

bool Budget::acquire([[maybe_unused]] std::size_t n) {
    // YOUR TASK:
    throw std::logic_error("TODO: Budget::acquire");
}

bool Budget::try_acquire([[maybe_unused]] std::size_t n) {
    // YOUR TASK:
    throw std::logic_error("TODO: Budget::try_acquire");
}

void Budget::release([[maybe_unused]] std::size_t n) {
    // YOUR TASK:
    throw std::logic_error("TODO: Budget::release");
}

void Budget::close() {
    // YOUR TASK:
    throw std::logic_error("TODO: Budget::close");
}

std::size_t Budget::available() const {
    // YOUR TASK:
    throw std::logic_error("TODO: Budget::available");
}

std::size_t Budget::waiting() const {
    // YOUR TASK:
    throw std::logic_error("TODO: Budget::waiting");
}
