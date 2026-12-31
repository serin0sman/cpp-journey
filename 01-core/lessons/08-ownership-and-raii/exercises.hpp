#pragma once
// Lesson 08: ownership and RAII. Everything here is edited in this file.

#include <cstddef>  // std::size_t
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

// ---------------------------------------------------------------------------
// Exercise 1. A Tracer writes "+name" to `log` when it is created and "-name"
// to the same log when it is destroyed. The log outlives every Tracer.
// ---------------------------------------------------------------------------
class Tracer {
public:
    // YOUR TASK: constructor, destructor, and the members they need.
    Tracer(std::vector<std::string>& log, std::string name) {
        (void)log;
        (void)name;
        throw std::logic_error("TODO: Tracer::Tracer");
    }
    ~Tracer() {
        // TODO
    }
    Tracer(const Tracer&) = delete;
    Tracer& operator=(const Tracer&) = delete;
};

// ---------------------------------------------------------------------------
// Exercise 2. TicketMachine is finished; do not change it. It is a resource with
// the usual shape: whoever takes a number must give it back exactly once.
// ---------------------------------------------------------------------------
class TicketMachine {
public:
    int take() {
        outstanding_.insert(next_);
        return next_++;
    }
    void give_back(int number) noexcept {
        if (outstanding_.erase(number) == 0) {
            ++bad_returns_;  // given back twice, or never taken
        }
    }
    std::size_t outstanding() const noexcept { return outstanding_.size(); }
    int bad_returns() const noexcept { return bad_returns_; }

private:
    std::set<int> outstanding_;
    int next_ = 1;
    int bad_returns_ = 0;
};

// YOUR TASK: a Ticket holds one number for exactly as long as it lives.
//   - creating it takes a number from `machine`, which outlives the Ticket
//   - destroying it gives that number back
//   - copying or copy-assigning a Ticket must not compile
class Ticket {
public:
    explicit Ticket(TicketMachine& machine) {
        (void)machine;
        throw std::logic_error("TODO: Ticket::Ticket");
    }
    ~Ticket() {
        // TODO
    }
    int number() const { throw std::logic_error("TODO: Ticket::number"); }
};

// ---------------------------------------------------------------------------
// Exercise 3. A stack of ints kept as a chain of nodes. Each node owns the one
// below it through a std::unique_ptr. No destructor, no new, no delete.
// Copying a LinkedStack must not compile; moving it must work. (If you choose
// the members well, you get both without writing anything.)
// ---------------------------------------------------------------------------
class LinkedStack {
public:
    // YOUR TASK: the three functions and the private members.
    void push(int value) {  // value becomes the new top
        (void)value;
        throw std::logic_error("TODO: LinkedStack::push");
    }
    std::optional<int> pop() {  // removes the top; empty optional if there is none
        throw std::logic_error("TODO: LinkedStack::pop");
    }
    std::size_t size() const { throw std::logic_error("TODO: LinkedStack::size"); }
};

// ---------------------------------------------------------------------------
// Exercise 4. Players of one team all see the same score.
// ---------------------------------------------------------------------------
struct Player {
    std::shared_ptr<int> score;
};

// YOUR TASK: `count` players who all share one score, which starts at 0. The
// score must be freed when the last of these players is destroyed.
inline std::vector<Player> make_team(std::size_t count) {
    (void)count;
    throw std::logic_error("TODO: make_team");
}
