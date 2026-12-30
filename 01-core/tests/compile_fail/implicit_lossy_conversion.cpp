// Must NOT compile: narrowing the representation of a quantity must be
// explicit. `Quantity<Length, int> n = 2.5_m;` is an implicit double -> int
// conversion and must be rejected; `Quantity<Length, int> n{2.5_m};` is fine.

#include <quantity/units.hpp>

using namespace quantity;
using namespace quantity::literals;

int main() {
    Quantity<Length, int> bad = 2.5_m;
    (void)bad;
}
