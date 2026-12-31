#include "exercises.hpp"

// HOW TO USE THIS FILE
// Do the YOUR TASK blocks from top to bottom. In each function, delete the
// placeholder lines between { and } (`(void)...`, `throw ...`, `// TODO`) and
// write your own code. Keep the function's first line unless the task says to
// change it. Add any #include you need at the top.

// ---- YOUR TASK (exercise 1): swap_values --------------------------------
// Takes:   a, b (int&): the caller's two variables
// Returns: nothing
// Do:      Exchange their values, without std::swap.
// Example: a = 3, b = 8 becomes a = 8, b = 3
// Hint:    You need one temporary variable.
void swap_values(int& a, int& b) {
    (void)a;
    (void)b;
    throw std::logic_error("TODO: swap_values");
}

// ---- YOUR TASK (exercise 2): translate ----------------------------------
// Takes:   p (Point&): the caller's point. dx, dy (int): how far to move
// Returns: nothing
// Do:      Change p itself: add dx to p.x and dy to p.y.
// Example: {1, 2} moved by (10, -5) becomes {11, -3}
void translate(Point& p, int dx, int dy) {
    (void)p;
    (void)dx;
    (void)dy;
    throw std::logic_error("TODO: translate");
}

// ---- YOUR TASK (exercise 2): translated ---------------------------------
// Takes:   p (const Point&): a point. dx, dy (int): how far to move
// Returns: Point, a new point, p moved by (dx, dy). p stays unchanged.
Point translated(const Point& p, int dx, int dy) {
    (void)p;
    (void)dx;
    (void)dy;
    throw std::logic_error("TODO: translated");
}

// ---- YOUR TASK (exercise 3): min_max ------------------------------------
// Takes:   data (const int*): the first number. size (std::size_t): how
//          many numbers, at least 1
// Returns: MinMax, {smallest, largest}
// Example: {3, -1, 9, 0} gives min -1 and max 9
// Hint:    Start both at data[0], then loop over the rest.
MinMax min_max(const int* data, std::size_t size) {
    (void)data;
    (void)size;
    throw std::logic_error("TODO: min_max");
}

// ---- YOUR TASK (exercise 4): find_first ---------------------------------
// Takes:   data (int*) and size (std::size_t): the array. target (int):
//          value to find
// Returns: int*, address of the first element equal to target, or nullptr
//          if there is none (also when size is 0)
// Example: in {4, 7, 7, 1}, target 7 gives &data[1]
int* find_first(int* data, std::size_t size, int target) {
    (void)data;
    (void)size;
    (void)target;
    throw std::logic_error("TODO: find_first");
}

// ---- YOUR TASK (exercise 5): farther_from_origin ------------------------
// Takes:   a, b (Point&): two points
// Returns: Point&, whichever is farther from (0, 0), or a if equally far.
//          Return a or b itself, not a copy.
// Hint:    Compare x*x + y*y, converted to long long before multiplying.
Point& farther_from_origin(Point& a, Point& b) {
    (void)a;
    (void)b;
    throw std::logic_error("TODO: farther_from_origin");
}
