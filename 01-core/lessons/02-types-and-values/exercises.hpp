#pragma once
// WHERE TO WRITE: exercises.cpp, which has the instructions.
//
// Lesson 02: types, values and arithmetic. Define these in exercises.cpp.

#include <stdexcept>

// Exercise 1. The mean of a and b. Correct for ANY two ints.
double average(int a, int b);

// Exercise 2. a - b as a signed number (negative when b is the larger one).
long long difference(unsigned a, unsigned b);

// Exercise 3. 1 + 2 + ... + n (0 when n == 0). Precondition: 0 <= n <= 1'000'000.
long long sum_up_to(int n);

// Exercise 4. The value of a hexadecimal digit: '0'..'9' give 0..9, 'a'..'f' and
// 'A'..'F' give 10..15, every other character gives -1.
int hex_digit_value(char c);

// Exercise 5. How many whole percent of `whole` is `part`, rounded down.
// Preconditions: whole > 0 and 0 <= part <= whole (both may be huge).
int percent_of(int part, int whole);

// Exercise 6. True when a + b does not fit in an int. The overflowing int
// addition must never actually be performed.
bool add_would_overflow(int a, int b);
