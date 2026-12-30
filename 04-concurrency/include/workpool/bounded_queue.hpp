#pragma once

#include <cstddef>
#include <optional>
#include <stdexcept>

// Contract level: this header declares the public API and its behavior contract.
// There are no stub definitions --- implementing every declared operation, and
// choosing the private state behind it, is your work. The tests in
// tests/test_bounded_queue.cpp are the detailed spec.

namespace workpool {

/// A fixed-capacity, thread-safe, multi-producer/multi-consumer queue.
///
/// The tests in tests/test_bounded_queue.cpp are the detailed spec.
/// Behavior contract:
///  - capacity must be >= 1; constructing with 0 throws std::invalid_argument.
///  - push(value) blocks while the queue is full. If the queue is closed
///    (or becomes closed while waiting), it returns false and enqueues nothing.
///    Otherwise it enqueues the value (moving it) and returns true.
///  - try_push(value) never blocks. Returns false if the queue is full or
///    closed; otherwise enqueues and returns true.
///  - pop() blocks while the queue is empty and not closed. Returns the oldest
///    value (FIFO). If the queue is empty and closed, returns std::nullopt.
///  - try_pop() never blocks. Returns std::nullopt only if the queue is empty;
///    if the queue is closed but non-empty, it still returns the oldest value.
///  - close() is idempotent. It wakes every blocked push() and pop(). Queued
///    values remain available to pop()/try_pop() until drained.
///  - closed(), size() and capacity() are safe to call from any thread.
///  - T must be move-constructible. All methods may be called concurrently.
template <class T>
class BoundedQueue {
public:
    explicit BoundedQueue(std::size_t capacity);

    BoundedQueue(const BoundedQueue&) = delete;
    BoundedQueue& operator=(const BoundedQueue&) = delete;

    bool push(T value);
    bool try_push(T value);
    std::optional<T> pop();
    std::optional<T> try_pop();

    void close();
    bool closed() const;
    std::size_t size() const;
    std::size_t capacity() const;

private:
    // Your private state goes here; the tests only use the public API above.
};

}  // namespace workpool
