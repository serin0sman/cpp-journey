#pragma once
// WHERE TO WRITE: exercises.cpp, which has the instructions.
// You also add the data member of JobQueue in this file (see below).
//
// Lesson 09: copy and move. Define the functions in exercises.cpp.

#include <cstddef>  // std::size_t
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

// Exercise 1. Returns everything that was in `source`, in order, and leaves
// `source` empty. No string may be copied.
std::vector<std::string> take_all(std::vector<std::string>& source);

// Exercise 2. A Mailbox keeps the messages it is given, oldest first.
// A caller who writes deliver(std::move(text)) must not pay for any copy; a
// caller who writes deliver(text) keeps `text` unchanged.
class Mailbox {
public:
    void deliver(std::string message);
    const std::vector<std::string>& messages() const { return messages_; }

private:
    std::vector<std::string> messages_;
};

// Exercise 3. All of `first` followed by all of `second`. The strings are moved
// into the result, never copied.
std::vector<std::string> concatenate(std::vector<std::string> first,
                                     std::vector<std::string> second);

// Exercise 4. A first-in, first-out queue of jobs. A job has exactly one owner:
// whoever holds the unique_ptr.
class JobQueue {
public:
    void submit(std::unique_ptr<std::string> job);
    std::unique_ptr<std::string> take();  // the oldest job; nullptr when empty
    std::size_t size() const;

private:
    // ---- YOUR TASK (exercise 4): JobQueue member ------------------------
    // Do:      Add a container that keeps jobs in order, such as
    //          std::deque<std::unique_ptr<std::string>> (from <deque>).
};

// Exercise 5. Owns a heap array of int, allocated with new[] (this once).
//   - Buffer(n) holds n zeros
//   - a copy (construction or assignment) has its own array with equal contents
//   - after a move construction the source is empty: size() 0, data() nullptr
//   - after a move assignment the source no longer refers to the stolen array
//   - nothing leaks and nothing is freed twice, also on x = x
class Buffer {
public:
    explicit Buffer(std::size_t size);
    ~Buffer();
    Buffer(const Buffer& other);
    Buffer& operator=(const Buffer& other);
    Buffer(Buffer&& other) noexcept;
    Buffer& operator=(Buffer&& other) noexcept;

    std::size_t size() const noexcept { return size_; }
    int* data() noexcept { return data_; }
    const int* data() const noexcept { return data_; }

private:
    int* data_ = nullptr;
    std::size_t size_ = 0;
};
