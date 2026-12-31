#include "exercises.hpp"

// HOW TO USE THIS FILE
// Do the YOUR TASK blocks from top to bottom. In each function, delete the
// placeholder lines between { and } (`(void)...`, `throw ...`, `// TODO`) and
// write your own code. Keep the function's first line unless the task says to
// change it. Add any #include you need at the top.

// ---- YOUR TASK (exercise 1): seconds_in ---------------------------------
// Takes:   hours, minutes, seconds (int)
// Returns: int, that whole length of time, in seconds
// Example: seconds_in(2, 3, 4) returns 7384
int seconds_in(int hours, int minutes, int seconds) {
    return 3600*hours + 60*minutes + seconds;
}

// ---- YOUR TASK (exercise 3): shop::line_total ---------------------------
// Takes:   unit_price (int): cents per item. quantity (int): number of
//          items
// Returns: int, the total price in cents
// Example: line_total(250, 4) returns 1000
int shop::line_total(int unit_price, int quantity) {
    return unit_price*quantity;
}

// ---- YOUR TASK (exercise 3): shop::bulk::line_total ---------------------
// Takes:   unit_price (int): cents per item. quantity (int): number of
//          items
// Returns: int, the total price in cents, with one tenth taken off for 10
//          or more items (integer division)
// Do:      Get the plain total by calling shop::line_total(...), then apply
//          the discount.
// Example: (100, 9) returns 900. (100, 10) returns 900. (99, 11) returns
//          981.
// Hint:    Without `shop::` the call finds this bulk function again and
//          calls itself forever.
int shop::bulk::line_total(int unit_price, int quantity) {
    if (quantity/10){return unit_price*quantity - (unit_price*quantity)/10;}
    return unit_price*quantity;
    
}

// ---- YOUR TASK (exercise 4): tally::add ---------------------------------
// Takes:   amount (int): may be negative
// Returns: nothing
// Do:      Add amount to a total that is remembered between calls.
//          1. Above this function, make an int variable in an unnamed
//             namespace, starting at 0. Do not call it `total`: that is the
//             next function's name.
//          2. Here, add amount to that variable.
// Hint:    The unnamed namespace syntax is in this lesson's README.

namespace {
    int running_sum = 0;
}

void tally::add(int amount) {
    running_sum += amount;
}

// ---- YOUR TASK (exercise 4): tally::total -------------------------------
// Takes:   nothing
// Returns: int, the running total (your variable from above)
// Example: after add(5) and add(7), total() returns 12
int tally::total() {
    return running_sum;
}
