#include "exercises.hpp"

// HOW TO USE THIS FILE
// Do the YOUR TASK blocks from top to bottom. In each function, delete the
// placeholder lines between { and } (`(void)...`, `throw ...`, `// TODO`) and
// write your own code. Keep the function's first line unless the task says to
// change it. Add any #include you need at the top.

// ---- YOUR TASK (exercise 1): average ------------------------------------
// Takes:   a, b (int): any values
// Returns: double, the mean of a and b
// Example: average(1, 2) returns 1.5
// Hint:    Convert to double before adding: adding ints can overflow, and
//          dividing ints drops the fraction.
double average(int a, int b) {
    (void)a;
    (void)b;
    throw std::logic_error("TODO: average");
}

// ---- YOUR TASK (exercise 2): difference ---------------------------------
// Takes:   a, b (unsigned, so never negative)
// Returns: long long, a - b, negative when b is the larger one
// Example: difference(3u, 5u) returns -2
// Hint:    Convert both to long long before subtracting.
long long difference(unsigned a, unsigned b) {
    (void)a;
    (void)b;
    throw std::logic_error("TODO: difference");
}

// ---- YOUR TASK (exercise 3): sum_up_to ----------------------------------
// Takes:   n (int): from 0 to 1000000
// Returns: long long, 1 + 2 + ... + n, or 0 when n is 0
// Example: sum_up_to(10) returns 55
// Hint:    Use a for loop and keep the total in a long long.
long long sum_up_to(int n) {
    (void)n;
    throw std::logic_error("TODO: sum_up_to");
}

// ---- YOUR TASK (exercise 4): hex_digit_value ----------------------------
// Takes:   c (char): one character
// Returns: int, '0' to '9' give 0 to 9, 'a' to 'f' and 'A' to 'F' give 10
//          to 15, anything else gives -1
// Example: '7' gives 7, 'B' gives 11, 'g' gives -1
// Hint:    c - '0' is the value of a decimal digit; letters work the same
//          way.
int hex_digit_value(char c) {
    (void)c;
    throw std::logic_error("TODO: hex_digit_value");
}

// ---- YOUR TASK (exercise 5): percent_of ---------------------------------
// Takes:   part, whole (int): whole > 0 and 0 <= part <= whole; both may be
//          huge
// Returns: int, what percent of whole `part` is, rounded down
// Example: percent_of(1, 3) returns 33
// Hint:    Multiply by 100 before dividing, and do it in long long.
int percent_of(int part, int whole) {
    (void)part;
    (void)whole;
    throw std::logic_error("TODO: percent_of");
}

// ---- YOUR TASK (exercise 6): add_would_overflow -------------------------
// Takes:   a, b (int)
// Returns: bool, true if a + b does not fit in an int
// Do:      Never actually do an int addition that overflows.
// Example: (largest int, 1) gives true. (1, 2) gives false.
// Hint:    Add as long long and compare with
//          std::numeric_limits<int>::max() and min() from <limits>.
bool add_would_overflow(int a, int b) {
    (void)a;
    (void)b;
    throw std::logic_error("TODO: add_would_overflow");
}
