#include "exercises.hpp"

// HOW TO USE THIS FILE
// Do the YOUR TASK blocks from top to bottom. In each function, delete the
// placeholder lines between { and } (`(void)...`, `throw ...`, `// TODO`) and
// write your own code. Keep the function's first line unless the task says to
// change it. Add any #include you need at the top.

// ---- YOUR TASK (exercise 1): Clicker::click -----------------------------
// Takes:   nothing
// Returns: nothing
// Do:      Add 1 to count_.
void Clicker::click() { throw std::logic_error("TODO: Clicker::click"); }
// ---- YOUR TASK (exercise 1): Clicker::reset -----------------------------
// Takes:   nothing
// Returns: nothing
// Do:      Set count_ to 0.
void Clicker::reset() { throw std::logic_error("TODO: Clicker::reset"); }
// ---- YOUR TASK (exercise 1): Clicker::value -----------------------------
// Takes:   nothing
// Returns: int, count_
// Do:      Also write `const` after value() here and in exercises.hpp.
int Clicker::value() { throw std::logic_error("TODO: Clicker::value"); }

// ---- YOUR TASK (exercise 2): UserId constructor -------------------------
// Takes:   raw (int): the user number
// Do:      Store raw in the member you add in exercises.hpp.
// Hint:    A member initialiser list looks like  : member_{raw} {}
UserId::UserId(int raw) {
    (void)raw;
    throw std::logic_error("TODO: UserId");
}

// ---- YOUR TASK (exercise 2): UserId::value ------------------------------
// Takes:   nothing
// Returns: int, the stored number
int UserId::value() const { throw std::logic_error("TODO: UserId::value"); }

// ---- YOUR TASK (exercise 3): next ---------------------------------------
// Takes:   light (Light)
// Returns: Light, the one after it: red, green, amber, then red again
// Hint:    Use a switch.
Light next(Light light) {
    (void)light;
    throw std::logic_error("TODO: next");
}

// ---- YOUR TASK (exercise 3): name ---------------------------------------
// Takes:   light (Light)
// Returns: std::string_view, "red", "amber" or "green"
std::string_view name(Light light) {
    (void)light;
    throw std::logic_error("TODO: name");
}

// ---- YOUR TASK (exercise 4): ClockTime constructor ----------------------
// Takes:   hour, minute (int): may be out of range or negative
// Do:      Store the time wrapped around the clock: hour 0 to 23, minute 0
//          to 59.
// Example: (25, -30) is 00:30. (-1, 0) is 23:00. (10, 75) is 11:15.
// Hint:    Store (hour * 60 + minute) % 1440, adding 1440 if that is
//          negative.
ClockTime::ClockTime(int hour, int minute) {
    (void)hour;
    (void)minute;
    throw std::logic_error("TODO: ClockTime");
}

// ---- YOUR TASK (exercise 4): ClockTime::hour ----------------------------
// Takes:   nothing
// Returns: int, the hour, 0 to 23
int ClockTime::hour() const { throw std::logic_error("TODO: ClockTime::hour"); }
// ---- YOUR TASK (exercise 4): ClockTime::minute --------------------------
// Takes:   nothing
// Returns: int, the minute, 0 to 59
int ClockTime::minute() const { throw std::logic_error("TODO: ClockTime::minute"); }

// ---- YOUR TASK (exercise 4): ClockTime::add_minutes ---------------------
// Takes:   delta (int): minutes to move, may be negative
// Returns: nothing
// Do:      Move the time, wrapping past midnight.
// Hint:    Use delta % 1440 before adding, so the sum cannot overflow.
void ClockTime::add_minutes(int delta) {
    (void)delta;
    throw std::logic_error("TODO: ClockTime::add_minutes");
}

// ---- YOUR TASK (exercise 5): Account constructor ------------------------
// Takes:   owner (std::string): the owner's name
// Do:      Remember the name. Balance starts at 0, history empty.
// Hint:    A const member can only be set in the initialiser list.
Account::Account(std::string owner) {
    (void)owner;
    throw std::logic_error("TODO: Account");
}

// ---- YOUR TASK (exercise 5): Account::owner -----------------------------
// Takes:   nothing
// Returns: const std::string&, the owner's name
const std::string& Account::owner() const { throw std::logic_error("TODO: Account::owner"); }
// ---- YOUR TASK (exercise 5): Account::balance ---------------------------
// Takes:   nothing
// Returns: int, the balance in cents
int Account::balance() const { throw std::logic_error("TODO: Account::balance"); }

// ---- YOUR TASK (exercise 5): Account::history ---------------------------
// Takes:   nothing
// Returns: const std::vector<int>&, the list of movements
const std::vector<int>& Account::history() const {
    throw std::logic_error("TODO: Account::history");
}

// ---- YOUR TASK (exercise 5): Account::deposit ---------------------------
// Takes:   cents (int): amount to pay in
// Returns: bool, false, changing nothing, if cents <= 0 or the balance
//          would not fit in an int. Otherwise true.
// Do:      On success add cents to the balance and append cents to the
//          history.
// Hint:    Check whether cents > largest int - balance.
bool Account::deposit(int cents) {
    (void)cents;
    throw std::logic_error("TODO: Account::deposit");
}

// ---- YOUR TASK (exercise 5): Account::withdraw --------------------------
// Takes:   cents (int): amount to take out
// Returns: bool, false, changing nothing, if cents <= 0 or more than the
//          balance. Otherwise true.
// Do:      On success subtract cents and append -cents to the history.
bool Account::withdraw(int cents) {
    (void)cents;
    throw std::logic_error("TODO: Account::withdraw");
}
