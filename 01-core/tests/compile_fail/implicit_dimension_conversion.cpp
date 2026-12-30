// Must NOT compile: a time cannot be converted implicitly to a length.
//
// This one already fails in the scaffold: `Quantity` has no converting
// constructor across different dimensions. Keep it that way.

#include <quantity/units.hpp>

using namespace quantity;
using namespace quantity::literals;

int main() {
    Quantity<Length> bad = 3.0_s;
    (void)bad;
}
