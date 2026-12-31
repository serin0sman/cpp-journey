#pragma once
// Lesson 04-04: atomics. tests.cpp is the spec; do not edit it.
// Unless a comment says otherwise, members may be called from any thread. No mutexes.

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <utility>

// Exercise 1: statistics over samples arriving from many threads.
class Meter {
public:
    void record(std::uint64_t sample);
    std::uint64_t count() const;
    std::uint64_t sum() const;
    std::uint64_t peak() const;  // 0 before the first sample

private:
    // YOUR TASK:
};

// Exercise 2
class Turnstile {
public:
    explicit Turnstile(std::uint32_t limit);
    bool try_enter();  // true for at most `limit` calls in total
    std::uint32_t admitted() const;
    std::uint32_t refused() const;

private:
    // YOUR TASK:
};

// Exercise 3: a value that is written once and then read by anyone, without locking.
template <class T>
class Published {
public:
    // Called at most once, by one thread.
    void publish([[maybe_unused]] T value) {
        // YOUR TASK:
        throw std::logic_error("TODO: Published::publish");
    }

    // nullptr until publish has happened; afterwards a pointer to the value, safe to
    // read through for as long as this object lives.
    const T* get() const {
        // YOUR TASK:
        throw std::logic_error("TODO: Published::get");
    }

private:
    // YOUR TASK:
};

// Exercise 4: a lock that waits by spinning. Call std::this_thread::yield() while spinning.
class SpinLock {
public:
    void lock();
    bool try_lock() noexcept {
        // YOUR TASK: take the lock only if it is free right now.
        return false;
    }
    void unlock() noexcept {
        // YOUR TASK:
    }

private:
    // YOUR TASK:
};

// Exercise 5: two threads take turns at ordinary, non-atomic data.
class Baton {
public:
    // Return once it is `side`'s turn (0 or 1; side 0 starts), spinning with
    // std::this_thread::yield() until then. Everything the other side did during its
    // turn must be complete and visible by the time this returns.
    void wait_for(int side) const;
    // End the current turn. Only the side whose turn it is calls this.
    void pass();

private:
    // YOUR TASK:
};

// Exercise 6
// A network link: `max_frame` is read by everyone and hardly ever written, `received`
// is hammered by the receiving thread, `sent` by the sending thread.
// YOUR TASK: change the layout so that no two of the three are on the same cache line
// (64 bytes on this machine). Keep the names, types and initial values.
struct LinkStats {
    std::uint32_t max_frame = 1500;
    std::atomic<std::uint64_t> received{0};
    std::atomic<std::uint64_t> sent{0};
};
