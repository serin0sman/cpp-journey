#pragma once
#include <chrono>
#include <thread>

// Poll until pred() is true. The deadline only stops a broken solution from hanging;
// a correct one never depends on how long anything takes.
template <class Pred>
bool eventually(Pred pred) {
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!pred()) {
        if (std::chrono::steady_clock::now() > deadline) return false;
        std::this_thread::yield();
    }
    return true;
}
