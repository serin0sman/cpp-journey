// Must NOT compile: a length cannot be expressed in seconds.
//
// Expected diagnostic (see cases.json): the failure must name the unit
// (Second), the quantity dimension (Length) and explain the mismatch.

#include <quantity/units.hpp>

using namespace quantity;
using namespace quantity::literals;

int main() {
    auto bad = (1.0_m).in<Second>();
    (void)bad;
}
