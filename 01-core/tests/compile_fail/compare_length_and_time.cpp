// Must NOT compile: ordering a length against a time.
//
// Expected diagnostic (see cases.json): the failure must name the dimensions
// involved (Length and Time) and explain that comparison is not allowed.

#include <quantity/units.hpp>

using namespace quantity;
using namespace quantity::literals;

int main() {
    bool bad = 1.0_m < 2.0_s;
    (void)bad;
}
