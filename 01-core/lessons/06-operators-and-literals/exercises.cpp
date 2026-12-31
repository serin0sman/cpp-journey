#include "exercises.hpp"

// Replace each body. The (void) lines only silence "unused parameter".

// YOUR TASK: exercise 1
Vec2& Vec2::operator+=(const Vec2& other) {
    (void)other;
    throw std::logic_error("TODO: Vec2::operator+=");
}

// YOUR TASK: exercise 1
Vec2 operator+(const Vec2& a, const Vec2& b) {
    (void)a;
    (void)b;
    throw std::logic_error("TODO: Vec2 + Vec2");
}

// YOUR TASK: exercise 1
Vec2 operator-(const Vec2& a, const Vec2& b) {
    (void)a;
    (void)b;
    throw std::logic_error("TODO: Vec2 - Vec2");
}

// YOUR TASK: exercise 1
Vec2 operator-(const Vec2& v) {
    (void)v;
    throw std::logic_error("TODO: -Vec2");
}

// YOUR TASK: exercise 2
Vec2 operator*(const Vec2& v, int factor) {
    (void)v;
    (void)factor;
    throw std::logic_error("TODO: Vec2 * int");
}

// YOUR TASK: exercise 2
Vec2 operator*(int factor, const Vec2& v) {
    (void)factor;
    (void)v;
    throw std::logic_error("TODO: int * Vec2");
}

// YOUR TASK: exercise 3
bool operator==(const Vec2& a, const Vec2& b) {
    (void)a;
    (void)b;
    throw std::logic_error("TODO: Vec2 == Vec2");
}

// YOUR TASK: exercise 3
std::ostream& operator<<(std::ostream& out, const Vec2& v) {
    (void)out;
    (void)v;
    throw std::logic_error("TODO: stream << Vec2");
}

// YOUR TASK: exercise 4
bool operator==(const Version& a, const Version& b) {
    (void)a;
    (void)b;
    throw std::logic_error("TODO: Version == Version");
}

// YOUR TASK: exercise 4
std::strong_ordering operator<=>(const Version& a, const Version& b) {
    (void)a;
    (void)b;
    throw std::logic_error("TODO: Version <=> Version");
}

namespace bytes::literals {

// YOUR TASK: exercise 5
ByteSize operator""_B(unsigned long long n) {
    (void)n;
    throw std::logic_error("TODO: _B");
}

// YOUR TASK: exercise 5
ByteSize operator""_KiB(unsigned long long n) {
    (void)n;
    throw std::logic_error("TODO: _KiB");
}

// YOUR TASK: exercise 5
ByteSize operator""_KiB(long double n) {
    (void)n;
    throw std::logic_error("TODO: _KiB (fractional)");
}

// YOUR TASK: exercise 5
ByteSize operator""_MiB(unsigned long long n) {
    (void)n;
    throw std::logic_error("TODO: _MiB");
}

}  // namespace bytes::literals
