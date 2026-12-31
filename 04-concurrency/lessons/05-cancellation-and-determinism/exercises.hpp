#pragma once
// Lesson 04-05: cancellation and determinism. tests.cpp is the spec; do not edit it.

#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <stop_token>
#include <vector>

// Exercise 1
// `count` rolls of a six-sided die (values 1..6). The result depends only on the three
// arguments: not on earlier calls, call order or the calling thread. Both seeds must
// matter, and so must which is which: the test compares 64 rolls to catch pairs that
// share a stream (as adding the two numbers would).
std::vector<int> roll_dice(std::uint32_t master_seed, std::uint32_t player, std::size_t count);

// Exercise 2
// Call visit(item) for the items in order, checking `stop` before each one. Return how
// many items were visited.
std::size_t process_until_stopped(std::stop_token stop, const std::vector<int>& items,
                                  const std::function<void(int)>& visit);

// Exercise 3: a value that somebody will provide later; waiting for it can be cancelled.
class Answer {
public:
    void set(int value);  // wakes every waiter
    // The value once there is one; nullopt if stop is requested while there is none.
    std::optional<int> wait(std::stop_token stop);
    std::size_t waiting() const;  // threads currently blocked inside wait()

private:
    // YOUR TASK:
};

// Exercise 4 (Linux)
// The CPU numbers the calling thread may run on, ascending.
std::vector<int> allowed_cpus();
// Restrict the calling thread, and only it, to this CPU. False (nothing changed) if the
// number is out of range or the system refuses.
bool pin_this_thread(int cpu);

// Exercise 5
// Call score(v) exactly once for every v in values, spread over `threads` OpenMP threads
// (threads >= 1), and return the sum of the results. score is safe to call concurrently.
template <class Score>
long long omp_total([[maybe_unused]] const std::vector<int>& values, [[maybe_unused]] int threads,
                    [[maybe_unused]] Score score) {
    // YOUR TASK:
    throw std::logic_error("TODO: omp_total");
}
