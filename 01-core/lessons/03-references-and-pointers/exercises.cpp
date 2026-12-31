#include "exercises.hpp"

// Replace each body. The (void) lines only silence "unused parameter".

// YOUR TASK: exercise 1
void swap_values(int& a, int& b) {
    (void)a;
    (void)b;
    throw std::logic_error("TODO: swap_values");
}

// YOUR TASK: exercise 2
void translate(Point& p, int dx, int dy) {
    (void)p;
    (void)dx;
    (void)dy;
    throw std::logic_error("TODO: translate");
}

// YOUR TASK: exercise 2
Point translated(const Point& p, int dx, int dy) {
    (void)p;
    (void)dx;
    (void)dy;
    throw std::logic_error("TODO: translated");
}

// YOUR TASK: exercise 3
MinMax min_max(const int* data, std::size_t size) {
    (void)data;
    (void)size;
    throw std::logic_error("TODO: min_max");
}

// YOUR TASK: exercise 4
int* find_first(int* data, std::size_t size, int target) {
    (void)data;
    (void)size;
    (void)target;
    throw std::logic_error("TODO: find_first");
}

// YOUR TASK: exercise 5
Point& farther_from_origin(Point& a, Point& b) {
    (void)a;
    (void)b;
    throw std::logic_error("TODO: farther_from_origin");
}
