#pragma once

#include <cstddef>
#include <optional>
#include <stdexcept>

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
    // TODO: add your storage and synchronization here.
    // You decide: mutex + one or two condition variables, deque vs ring buffer,
    // how values are moved in and out. Write the choice in docs/decisions.md.
};

// ============================ implement below ============================
// Replace each stub with a real implementation. The stubs throw so the test
// suite fails until you start.
//
// Things to get right:
//  - Always re-check the predicate in a loop around condition_variable::wait;
//    wakes can be spurious.
//  - close() must wake BOTH blocked producers and blocked consumers.
//  - A blocked push() that is woken by close() returns false without enqueuing.
//  - pop() on a closed-but-non-empty queue returns remaining items first.
//  - size()/capacity()/closed() must not race with the other methods.

template <class T>
BoundedQueue<T>::BoundedQueue(std::size_t capacity) {
    (void)capacity;
    throw std::logic_error("TODO: implement BoundedQueue::BoundedQueue");
}

template <class T>
bool BoundedQueue<T>::push(T value) {
    (void)value;
    throw std::logic_error("TODO: implement BoundedQueue::push");
}

template <class T>
bool BoundedQueue<T>::try_push(T value) {
    (void)value;
    throw std::logic_error("TODO: implement BoundedQueue::try_push");
}

template <class T>
std::optional<T> BoundedQueue<T>::pop() {
    throw std::logic_error("TODO: implement BoundedQueue::pop");
}

template <class T>
std::optional<T> BoundedQueue<T>::try_pop() {
    throw std::logic_error("TODO: implement BoundedQueue::try_pop");
}

template <class T>
void BoundedQueue<T>::close() {
    throw std::logic_error("TODO: implement BoundedQueue::close");
}

template <class T>
bool BoundedQueue<T>::closed() const {
    throw std::logic_error("TODO: implement BoundedQueue::closed");
}

template <class T>
std::size_t BoundedQueue<T>::size() const {
    throw std::logic_error("TODO: implement BoundedQueue::size");
}

template <class T>
std::size_t BoundedQueue<T>::capacity() const {
    throw std::logic_error("TODO: implement BoundedQueue::capacity");
}

}  // namespace workpool

