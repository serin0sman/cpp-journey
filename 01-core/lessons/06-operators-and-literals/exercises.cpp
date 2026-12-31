#include "exercises.hpp"

// HOW TO USE THIS FILE
// Do the YOUR TASK blocks from top to bottom. In each function, delete the
// placeholder lines between { and } (`(void)...`, `throw ...`, `// TODO`) and
// write your own code. Keep the function's first line unless the task says to
// change it. Add any #include you need at the top.

// ---- YOUR TASK (exercise 1): += -----------------------------------------
// Takes:   other (const Vec2&)
// Returns: Vec2&, this object (`return *this;`)
// Do:      Add other.x to x and other.y to y.
Vec2& Vec2::operator+=(const Vec2& other) {
    (void)other;
    throw std::logic_error("TODO: Vec2::operator+=");
}

// ---- YOUR TASK (exercise 1): a + b --------------------------------------
// Takes:   a, b (const Vec2&)
// Returns: Vec2, the x values added and the y values added
// Example: {1, 2} + {10, -20} is {11, -18}
Vec2 operator+(const Vec2& a, const Vec2& b) {
    (void)a;
    (void)b;
    throw std::logic_error("TODO: Vec2 + Vec2");
}

// ---- YOUR TASK (exercise 1): a - b --------------------------------------
// Takes:   a, b (const Vec2&)
// Returns: Vec2, a's x and y minus b's
Vec2 operator-(const Vec2& a, const Vec2& b) {
    (void)a;
    (void)b;
    throw std::logic_error("TODO: Vec2 - Vec2");
}

// ---- YOUR TASK (exercise 1): -v -----------------------------------------
// Takes:   v (const Vec2&)
// Returns: Vec2, v with both signs flipped
Vec2 operator-(const Vec2& v) {
    (void)v;
    throw std::logic_error("TODO: -Vec2");
}

// ---- YOUR TASK (exercise 2): v * number ---------------------------------
// Takes:   v (const Vec2&). factor (int)
// Returns: Vec2, x and y multiplied by factor
Vec2 operator*(const Vec2& v, int factor) {
    (void)v;
    (void)factor;
    throw std::logic_error("TODO: Vec2 * int");
}

// ---- YOUR TASK (exercise 2): number * v ---------------------------------
// Takes:   factor (int). v (const Vec2&)
// Returns: Vec2, the same as v * factor
Vec2 operator*(int factor, const Vec2& v) {
    (void)factor;
    (void)v;
    throw std::logic_error("TODO: int * Vec2");
}

// ---- YOUR TASK (exercise 3): Vec2 == ------------------------------------
// Takes:   a, b (const Vec2&)
// Returns: bool, true when both x and y are equal
bool operator==(const Vec2& a, const Vec2& b) {
    (void)a;
    (void)b;
    throw std::logic_error("TODO: Vec2 == Vec2");
}

// ---- YOUR TASK (exercise 3): printing -----------------------------------
// Takes:   out (std::ostream&): where to write. v: the vector
// Returns: std::ostream&, out
// Do:      Write v as (x, y), for example (3, -4).
std::ostream& operator<<(std::ostream& out, const Vec2& v) {
    (void)out;
    (void)v;
    throw std::logic_error("TODO: stream << Vec2");
}

// ---- YOUR TASK (exercise 4): Version == ---------------------------------
// Takes:   a, b (const Version&)
// Returns: bool, true when series, revision and beta are all equal
bool operator==(const Version& a, const Version& b) {
    (void)a;
    (void)b;
    throw std::logic_error("TODO: Version == Version");
}

// ---- YOUR TASK (exercise 4): Version <=> --------------------------------
// Takes:   a, b (const Version&)
// Returns: std::strong_ordering::less, equal or greater: how a compares
//          with b
// Do:      Order by series, then revision. If both match, the beta is less
//          than the final release.
// Example: 2.0 beta is less than 2.0
// Hint:    false sorts before true, so compare the beta flags in swapped
//          order.
std::strong_ordering operator<=>(const Version& a, const Version& b) {
    (void)a;
    (void)b;
    throw std::logic_error("TODO: Version <=> Version");
}

namespace bytes::literals {

// ---- YOUR TASK (exercise 5): _B -----------------------------------------
// Takes:   n (unsigned long long): the number before _B
// Returns: ByteSize holding n bytes
// Example: 7_B holds 7
ByteSize operator""_B(unsigned long long n) {
    (void)n;
    throw std::logic_error("TODO: _B");
}

// ---- YOUR TASK (exercise 5): _KiB (whole) -------------------------------
// Takes:   n (unsigned long long): number of KiB
// Returns: ByteSize holding n * 1024 bytes
// Example: 2_KiB holds 2048
ByteSize operator""_KiB(unsigned long long n) {
    (void)n;
    throw std::logic_error("TODO: _KiB");
}

// ---- YOUR TASK (exercise 5): _KiB (fraction) ----------------------------
// Takes:   n (long double): number of KiB, such as 1.5
// Returns: ByteSize holding n * 1024 bytes, any fraction of a byte dropped
// Example: 1.3_KiB holds 1331
// Hint:    static_cast<unsigned long long>(...) drops the fraction.
ByteSize operator""_KiB(long double n) {
    (void)n;
    throw std::logic_error("TODO: _KiB (fractional)");
}

// ---- YOUR TASK (exercise 5): _MiB ---------------------------------------
// Takes:   n (unsigned long long): number of MiB
// Returns: ByteSize holding n * 1024 * 1024 bytes
// Example: 3_MiB holds 3145728
ByteSize operator""_MiB(unsigned long long n) {
    (void)n;
    throw std::logic_error("TODO: _MiB");
}

}  // namespace bytes::literals
