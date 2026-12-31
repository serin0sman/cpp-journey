#include "exercises.hpp"

// Replace each body. The (void) lines only silence "unused parameter".

// YOUR TASK: exercise 1
void Clicker::click() { throw std::logic_error("TODO: Clicker::click"); }
void Clicker::reset() { throw std::logic_error("TODO: Clicker::reset"); }
int Clicker::value() { throw std::logic_error("TODO: Clicker::value"); }

// YOUR TASK: exercise 2
UserId::UserId(int raw) {
    (void)raw;
    throw std::logic_error("TODO: UserId");
}

int UserId::value() const { throw std::logic_error("TODO: UserId::value"); }

// YOUR TASK: exercise 3
Light next(Light light) {
    (void)light;
    throw std::logic_error("TODO: next");
}

std::string_view name(Light light) {
    (void)light;
    throw std::logic_error("TODO: name");
}

// YOUR TASK: exercise 4
ClockTime::ClockTime(int hour, int minute) {
    (void)hour;
    (void)minute;
    throw std::logic_error("TODO: ClockTime");
}

int ClockTime::hour() const { throw std::logic_error("TODO: ClockTime::hour"); }
int ClockTime::minute() const { throw std::logic_error("TODO: ClockTime::minute"); }

void ClockTime::add_minutes(int delta) {
    (void)delta;
    throw std::logic_error("TODO: ClockTime::add_minutes");
}

// YOUR TASK: exercise 5
Account::Account(std::string owner) {
    (void)owner;
    throw std::logic_error("TODO: Account");
}

const std::string& Account::owner() const { throw std::logic_error("TODO: Account::owner"); }
int Account::balance() const { throw std::logic_error("TODO: Account::balance"); }

const std::vector<int>& Account::history() const {
    throw std::logic_error("TODO: Account::history");
}

bool Account::deposit(int cents) {
    (void)cents;
    throw std::logic_error("TODO: Account::deposit");
}

bool Account::withdraw(int cents) {
    (void)cents;
    throw std::logic_error("TODO: Account::withdraw");
}
