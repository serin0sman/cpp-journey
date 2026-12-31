#include "exercises.hpp"

void Meter::record([[maybe_unused]] std::uint64_t sample) {
    // YOUR TASK:
    throw std::logic_error("TODO: Meter::record");
}

std::uint64_t Meter::count() const {
    // YOUR TASK:
    throw std::logic_error("TODO: Meter::count");
}

std::uint64_t Meter::sum() const {
    // YOUR TASK:
    throw std::logic_error("TODO: Meter::sum");
}

std::uint64_t Meter::peak() const {
    // YOUR TASK:
    throw std::logic_error("TODO: Meter::peak");
}

Turnstile::Turnstile([[maybe_unused]] std::uint32_t limit) {
    // YOUR TASK:
    throw std::logic_error("TODO: Turnstile");
}

bool Turnstile::try_enter() {
    // YOUR TASK:
    throw std::logic_error("TODO: Turnstile::try_enter");
}

std::uint32_t Turnstile::admitted() const {
    // YOUR TASK:
    throw std::logic_error("TODO: Turnstile::admitted");
}

std::uint32_t Turnstile::refused() const {
    // YOUR TASK:
    throw std::logic_error("TODO: Turnstile::refused");
}

void SpinLock::lock() {
    // YOUR TASK:
    throw std::logic_error("TODO: SpinLock::lock");
}

void Baton::wait_for([[maybe_unused]] int side) const {
    // YOUR TASK:
    throw std::logic_error("TODO: Baton::wait_for");
}

void Baton::pass() {
    // YOUR TASK:
    throw std::logic_error("TODO: Baton::pass");
}
