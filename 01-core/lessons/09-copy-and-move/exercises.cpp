#include "exercises.hpp"

std::vector<std::string> take_all(std::vector<std::string>& source) {
    // YOUR TASK: exercise 1
    (void)source;
    throw std::logic_error("TODO: take_all");
}

void Mailbox::deliver(std::string message) {
    // YOUR TASK: exercise 2
    (void)message;
    throw std::logic_error("TODO: Mailbox::deliver");
}

std::vector<std::string> concatenate(std::vector<std::string> first,
                                     std::vector<std::string> second) {
    // YOUR TASK: exercise 3
    (void)first;
    (void)second;
    throw std::logic_error("TODO: concatenate");
}

// YOUR TASK: exercise 4 (add the members in exercises.hpp)
void JobQueue::submit(std::unique_ptr<std::string> job) {
    (void)job;
    throw std::logic_error("TODO: JobQueue::submit");
}

std::unique_ptr<std::string> JobQueue::take() {
    throw std::logic_error("TODO: JobQueue::take");
}

std::size_t JobQueue::size() const {
    throw std::logic_error("TODO: JobQueue::size");
}

// YOUR TASK: exercise 5, all six functions below
Buffer::Buffer(std::size_t size) {
    (void)size;
    throw std::logic_error("TODO: Buffer::Buffer(size)");
}

Buffer::~Buffer() {
    // TODO
}

Buffer::Buffer(const Buffer& other) {
    (void)other;
    throw std::logic_error("TODO: Buffer copy constructor");
}

Buffer& Buffer::operator=(const Buffer& other) {
    (void)other;
    throw std::logic_error("TODO: Buffer copy assignment");
}

Buffer::Buffer(Buffer&& other) noexcept {
    (void)other;
    // TODO
}

Buffer& Buffer::operator=(Buffer&& other) noexcept {
    (void)other;
    // TODO
    return *this;
}
