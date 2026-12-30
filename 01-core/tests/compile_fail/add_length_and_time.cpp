// Must NOT compile: a length plus a time.
//
// Expected diagnostic (see cases.json): the failure must name the dimensions
// involved (Length and Time) and explain that dimensions differ. The scaffold
// operators are unconstrained, so this currently compiles; add the check in
// include/quantity/quantity.hpp.

#include <quantity/units.hpp>

using namespace quantity;
using namespace quantity::literals;

int main() {
    auto bad = 1.0_m + 2.0_s;
    (void)bad;
}
