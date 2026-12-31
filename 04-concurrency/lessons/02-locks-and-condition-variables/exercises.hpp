#pragma once
// Lesson 04-02: locks and condition variables. tests.cpp is the spec; do not edit it.
// Every member function here may be called from any thread at any time.

#include <condition_variable>
#include <cstddef>
#include <mutex>
#include <stdexcept>
#include <string>
#include <unordered_map>

// Exercise 1: points per player.
class Scoreboard {
public:
    void add(const std::string& player, int points);
    int total(const std::string& player) const;  // 0 for an unknown player
    std::size_t players() const;

private:
    // YOUR TASK: the data and whatever guards it.
};

// Exercise 2
struct Account {
    std::mutex mutex;  // guards balance
    long long balance = 0;
};

// Move `amount` from `from` to `to` in one step: nobody holding both locks can see the
// money missing or doubled. If from.balance < amount, change nothing and return false.
// `from` and `to` may be the same account; then nothing changes (and the same rule
// decides the return value). amount is never negative.
bool transfer(Account& from, Account& to, long long amount);

// A consistent sum of the two balances. `a` and `b` are different accounts.
long long combined_balance(Account& a, Account& b);

// Exercise 3: a one-way door.
class Gate {
public:
    void wait();  // returns once open() has been called (before or during this wait)
    void open();  // idempotent; releases everybody
    bool is_open() const;
    std::size_t waiting() const;  // threads currently blocked inside wait()

private:
    // YOUR TASK:
};

// Exercise 4: a fixed number of interchangeable units (say, megabytes of scratch memory).
class Budget {
public:
    explicit Budget(std::size_t units);

    // Block until n units are free, take them, return true. Return false, taking
    // nothing, if the budget is closed (before the call or while waiting).
    // n larger than the whole budget could never succeed: throw std::invalid_argument.
    // Every waiter whose request fits must get to proceed; no fairness order is required.
    bool acquire(std::size_t n);
    bool try_acquire(std::size_t n);  // never blocks; false if closed or not enough free
    void release(std::size_t n);      // give back units you took; allowed after close
    void close();                     // idempotent; wakes every blocked acquire
    std::size_t available() const;
    std::size_t waiting() const;  // threads currently blocked inside acquire()

private:
    // YOUR TASK:
};
