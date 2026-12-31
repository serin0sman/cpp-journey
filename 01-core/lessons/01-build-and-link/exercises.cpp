#include "exercises.hpp"

// Each stub throws, so its test fails. Replace the two lines in a body with
// your own code. `(void)name;` only silences the "unused parameter" warning.

// YOUR TASK: exercise 1
int seconds_in(int hours, int minutes, int seconds) {
    (void)hours;
    (void)minutes;
    (void)seconds;
    throw std::logic_error("TODO: seconds_in");
}

// YOUR TASK: exercise 3
int shop::line_total(int unit_price, int quantity) {
    (void)unit_price;
    (void)quantity;
    throw std::logic_error("TODO: shop::line_total");
}

// YOUR TASK: exercise 3
int shop::bulk::line_total(int unit_price, int quantity) {
    (void)unit_price;
    (void)quantity;
    throw std::logic_error("TODO: shop::bulk::line_total");
}

// YOUR TASK: exercise 4. The total needs somewhere to live that no other .cpp
// file can see.
void tally::add(int amount) {
    (void)amount;
    throw std::logic_error("TODO: tally::add");
}

// YOUR TASK: exercise 4
int tally::total() {
    throw std::logic_error("TODO: tally::total");
}
