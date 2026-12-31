#include "exercises.hpp"

// HOW TO USE THIS FILE
// Do the YOUR TASK blocks from top to bottom. In each function, delete the
// placeholder lines between { and } (`(void)...`, `throw ...`, `// TODO`) and
// write your own code. Keep the function's first line unless the task says to
// change it. Add any #include you need at the top.

// ---- YOUR TASK (exercise 1): take_all -----------------------------------
// Takes:   source (std::vector<std::string>&)
// Returns: vector of strings, everything that was in source, in order
// Do:      Leave source empty and copy no string.
// Hint:    std::move the vector into a new one, then source.clear().
std::vector<std::string> take_all(std::vector<std::string>& source) {
    (void)source;
    throw std::logic_error("TODO: take_all");
}

// ---- YOUR TASK (exercise 2): Mailbox::deliver ---------------------------
// Takes:   message (std::string)
// Returns: nothing
// Do:      Add it to the end of messages_ without copying it again.
// Hint:    std::move it in.
void Mailbox::deliver(std::string message) {
    (void)message;
    throw std::logic_error("TODO: Mailbox::deliver");
}

// ---- YOUR TASK (exercise 3): concatenate --------------------------------
// Takes:   first, second (vectors of strings)
// Returns: vector of strings, all of first, then all of second
// Do:      Move the strings, never copy them.
// Hint:    first can become the result. Loop over second with std::string&
//          and push_back(std::move(word)).
std::vector<std::string> concatenate(std::vector<std::string> first,
                                     std::vector<std::string> second) {
    (void)first;
    (void)second;
    throw std::logic_error("TODO: concatenate");
}

// ---- YOUR TASK (exercise 4): JobQueue::submit ---------------------------
// Takes:   job (std::unique_ptr<std::string>)
// Returns: nothing
// Do:      Put it at the back of the queue (add the member in
//          exercises.hpp).
// Hint:    std::move it in.
void JobQueue::submit(std::unique_ptr<std::string> job) {
    (void)job;
    throw std::logic_error("TODO: JobQueue::submit");
}

// ---- YOUR TASK (exercise 4): JobQueue::take -----------------------------
// Takes:   nothing
// Returns: std::unique_ptr<std::string>, the oldest job, removed from the
//          queue, or nullptr if empty
std::unique_ptr<std::string> JobQueue::take() {
    throw std::logic_error("TODO: JobQueue::take");
}

// ---- YOUR TASK (exercise 4): JobQueue::size -----------------------------
// Takes:   nothing
// Returns: std::size_t, how many jobs are waiting
std::size_t JobQueue::size() const {
    throw std::logic_error("TODO: JobQueue::size");
}

// ---- YOUR TASK (exercise 5): Buffer(size) -------------------------------
// Takes:   size (std::size_t): how many ints
// Do:      Make an array of that many zeros. Set data_ and size_.
// Hint:    new int[size]{}
Buffer::Buffer(std::size_t size) {
    (void)size;
    throw std::logic_error("TODO: Buffer::Buffer(size)");
}

// ---- YOUR TASK (exercise 5): destructor ---------------------------------
// Takes:   nothing
// Do:      Free the array with delete[].
Buffer::~Buffer() {
    // TODO
}

// ---- YOUR TASK (exercise 5): copy constructor ---------------------------
// Takes:   other (const Buffer&): the buffer to copy
// Do:      Give this buffer its own array with the same contents.
// Hint:    Allocate, std::copy (from <algorithm>), set size_.
Buffer::Buffer(const Buffer& other) {
    (void)other;
    throw std::logic_error("TODO: Buffer copy constructor");
}

// ---- YOUR TASK (exercise 5): copy assignment ----------------------------
// Takes:   other (const Buffer&): the buffer to copy
// Returns: Buffer&, *this
// Do:      Replace the contents with a copy of other's. x = x must work.
//          1. Make the new array and copy into it.
//          2. delete[] the old one.
//          3. Keep the new array and size.
Buffer& Buffer::operator=(const Buffer& other) {
    (void)other;
    throw std::logic_error("TODO: Buffer copy assignment");
}

// ---- YOUR TASK (exercise 5): move constructor ---------------------------
// Takes:   other (Buffer&&): a buffer you may empty
// Do:      Take its array. Leave it with data_ == nullptr and size_ == 0.
// Hint:    std::exchange from <utility>.
Buffer::Buffer(Buffer&& other) noexcept {
    (void)other;
    // TODO
}

// ---- YOUR TASK (exercise 5): move assignment ----------------------------
// Takes:   other (Buffer&&): a buffer you may empty
// Returns: Buffer&, *this
// Do:      Free your array, take other's, leave other empty. Do nothing if
//          other is this object.
// Hint:    Check `this != &other`.
Buffer& Buffer::operator=(Buffer&& other) noexcept {
    (void)other;
    // TODO
    return *this;
}
