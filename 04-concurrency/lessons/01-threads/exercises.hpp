#pragma once
// Lesson 04-01: threads. tests.cpp is the spec; do not edit it.

#include <cstddef>
#include <exception>
#include <stdexcept>
#include <thread>
#include <vector>

// Exercise 1
// Call fn(index) once for every index in [0, count), each call on its own new thread.
// Start all the threads before you wait for any of them (the test's calls wait for one
// another, so one-at-a-time does not pass). Return only after every call has finished.
// fn does not throw and is safe to call concurrently: the threads may share one fn or
// each have their own copy.
template <class Fn>
void run_workers([[maybe_unused]] std::size_t count, [[maybe_unused]] Fn fn) {
    // YOUR TASK:
    throw std::logic_error("TODO: run_workers");
}

// Exercise 2
// Cut `data` into `threads` contiguous slices, in order, and sum each slice on its own
// thread. Slice sizes differ by at most one and the longer slices come first.
// result[i] is the sum of slice i, and result.size() == threads (slices may be empty).
// threads == 0 throws std::invalid_argument.
std::vector<long long> slice_sums(const std::vector<int>& data, std::size_t threads);

// Exercise 3
// Owns std::thread objects (std::thread on purpose, not jthread).
class ThreadGroup {
public:
    ThreadGroup() = default;
    ~ThreadGroup() {
        // YOUR TASK: no thread may be destroyed unjoined. Destructors must not throw.
    }
    ThreadGroup(const ThreadGroup&) = delete;
    ThreadGroup& operator=(const ThreadGroup&) = delete;

    // Start a new thread running fn() and keep it.
    template <class Fn>
    void spawn([[maybe_unused]] Fn fn) {
        // YOUR TASK:
        throw std::logic_error("TODO: ThreadGroup::spawn");
    }

    // Join every thread that has not been joined yet. Calling it again does nothing.
    void join_all();

    // Number of threads spawned and not yet joined (finished or not).
    std::size_t pending() const;

private:
    std::vector<std::thread> threads_;
};

// Exercise 4
// Run fn() on a new thread and wait for it. Return a null std::exception_ptr if fn
// returned normally, otherwise the exception it threw, ready to be rethrown here.
template <class Fn>
std::exception_ptr error_from_thread([[maybe_unused]] Fn fn) {
    // YOUR TASK:
    throw std::logic_error("TODO: error_from_thread");
}
