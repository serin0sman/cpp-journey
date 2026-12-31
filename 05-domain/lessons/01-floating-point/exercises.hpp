#pragma once
// Lesson 01: floating point. Define these in exercises.cpp.

#include <span>
#include <utility>  // std::pair

// Exercise 1. True when |a - b| <= the larger of abs_tol and
// rel_tol * max(|a|, |b|). NaN is close to nothing. An infinity is close only
// to the same infinity.
bool close_enough(double a, double b, double abs_tol, double rel_tol);

// Exercise 2. The distance from x (finite) to the next double towards +infinity.
double gap_above(double x);

// Exercise 3. sqrt(x + 1) - sqrt(x) for x >= 0, with relative error <= 1e-14.
double root_gap(double x);

// Exercise 4. Both roots of a*x*x + b*x + c, smaller first, each with relative
// error <= 1e-12. You may assume a != 0, two real roots that are not nearly
// equal, and no overflow in b*b.
std::pair<double, double> quadratic_roots(double a, double b, double c);

// Exercise 5. The sum of the values using compensated summation. It must stay
// accurate even when a term is far larger than the running sum.
double compensated_sum(std::span<const double> values);
