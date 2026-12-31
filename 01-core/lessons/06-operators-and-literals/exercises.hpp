#pragma once
// WHERE TO WRITE: exercises.cpp, which has the instructions.
//
// Lesson 06: operators and user-defined literals. Define these in exercises.cpp.

#include <compare>
#include <ostream>
#include <stdexcept>

struct Vec2 {
    int x{0};
    int y{0};

    // Exercise 1. Add `other` into this vector; returns this vector.
    Vec2& operator+=(const Vec2& other);
};

// Exercise 1. Component-wise sum, difference and negation.
Vec2 operator+(const Vec2& a, const Vec2& b);
Vec2 operator-(const Vec2& a, const Vec2& b);
Vec2 operator-(const Vec2& v);

// Exercise 2. Scaling, with the number on either side.
Vec2 operator*(const Vec2& v, int factor);
Vec2 operator*(int factor, const Vec2& v);

// Exercise 3. Equality, and printing in the form (x, y), for example "(3, -4)".
bool operator==(const Vec2& a, const Vec2& b);
std::ostream& operator<<(std::ostream& out, const Vec2& v);

// Exercise 4. Versions order by series, then by revision. With both equal, the
// beta comes BEFORE the final release. Equal means all three members equal.
struct Version {
    int series{0};
    int revision{0};
    bool beta{false};
};

bool operator==(const Version& a, const Version& b);
std::strong_ordering operator<=>(const Version& a, const Version& b);

// Exercise 5. Literals for sizes in bytes: 1 KiB is 1024 B, 1 MiB is 1024 KiB.
// A fraction of a byte (only possible with 1.3_KiB and the like) is dropped.
namespace bytes {

struct ByteSize {
    unsigned long long count{0};
    bool operator==(const ByteSize&) const = default;
};

namespace literals {
ByteSize operator""_B(unsigned long long n);
ByteSize operator""_KiB(unsigned long long n);
ByteSize operator""_KiB(long double n);  // 1.5_KiB
ByteSize operator""_MiB(unsigned long long n);
}  // namespace literals

}  // namespace bytes
