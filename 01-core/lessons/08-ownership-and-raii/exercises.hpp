#pragma once
// Lesson 08: ownership and RAII. Everything here is edited in this file.

#include <cstddef>  // std::size_t
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

// HOW TO USE THIS FILE
// You write your code here. Do the YOUR TASK blocks from top to bottom,
// replacing the placeholder lines (`(void)...`, `throw ...`, `// TODO`).
// Add any #include you need at the top.

// ---------------------------------------------------------------------------
// Exercise 1. A Tracer writes "+name" to `log` when it is created and "-name"
// to the same log when it is destroyed. The log outlives every Tracer.
// ---------------------------------------------------------------------------
class Tracer {
public:
    // ---- YOUR TASK (exercise 1): Tracer constructor ---------------------
    // Takes:   log (vector of strings&): where to write. name (std::string)
    // Do:      1. Add private members: a std::vector<std::string>& and a
    //             std::string.
    //          2. Set them in the initialiser list, then add "+" + name to
    //             the log.
    Tracer(std::vector<std::string>& log, std::string name) {
        (void)log;
        (void)name;
        throw std::logic_error("TODO: Tracer::Tracer");
    }
    // ---- YOUR TASK (exercise 1): Tracer destructor ----------------------
    // Takes:   nothing
    // Do:      Add "-" + name to the log.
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

class Ticket {
public:
    // ---- YOUR TASK (exercise 2): Ticket constructor ---------------------
    // Takes:   machine (TicketMachine&): hands out numbers
    // Do:      1. Add private members: a TicketMachine& and an int.
    //          2. Store the machine and take a number with machine.take().
    //          3. Declare the copy constructor and copy assignment `=
    //             delete`, as Tracer does.
    explicit Ticket(TicketMachine& machine) {
        (void)machine;
        throw std::logic_error("TODO: Ticket::Ticket");
    }
    // ---- YOUR TASK (exercise 2): Ticket destructor ----------------------
    // Takes:   nothing
    // Do:      Give the number back with give_back.
    ~Ticket() {
        // TODO
    }
    // ---- YOUR TASK (exercise 2): Ticket::number -------------------------
    // Takes:   nothing
    // Returns: int, the number this ticket holds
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
    // ---- YOUR TASK (exercise 3): LinkedStack::push ----------------------
    // Takes:   value (int): the new top item
    // Returns: nothing
    // Do:      First add the private parts: a struct Node (an int, and a
    //          std::unique_ptr<Node> to the node below), a
    //          std::unique_ptr<Node> for the top, and a std::size_t count.
    //          Then make a node with std::make_unique, move the old top
    //          under it, make it the top and raise the count.
    void push(int value) {  // value becomes the new top
        (void)value;
        throw std::logic_error("TODO: LinkedStack::push");
    }
    // ---- YOUR TASK (exercise 3): LinkedStack::pop -----------------------
    // Takes:   nothing
    // Returns: std::optional<int>, the top value, or std::nullopt if empty
    // Do:      Also remove it: move the node below into top and lower the
    //          count.
    std::optional<int> pop() {  // removes the top; empty optional if there is none
        throw std::logic_error("TODO: LinkedStack::pop");
    }
    // ---- YOUR TASK (exercise 3): LinkedStack::size ----------------------
    // Takes:   nothing
    // Returns: std::size_t, how many items there are
    std::size_t size() const { throw std::logic_error("TODO: LinkedStack::size"); }
};

// ---------------------------------------------------------------------------
// Exercise 4. Players of one team all see the same score.
// ---------------------------------------------------------------------------
struct Player {
    std::shared_ptr<int> score;
};

// ---- YOUR TASK (exercise 4): make_team ----------------------------------
// Takes:   count (std::size_t): number of players
// Returns: std::vector<Player>, count players who share ONE score starting
//          at 0
// Hint:    Make one std::make_shared<int>(0) and copy it into each player.
inline std::vector<Player> make_team(std::size_t count) {
    (void)count;
    throw std::logic_error("TODO: make_team");
}
