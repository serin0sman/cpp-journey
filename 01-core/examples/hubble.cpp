// Hubble time in SI units — a standalone consumer of the installed `quantity`
// package.
//
// Physics: H0 = 70 km / s / Mpc, with 1 Mpc = 3.0856775814913673e22 m.
// H0 has dimension 1/time, and the Hubble time is t_H = 1 / H0.
//
// Expected output once the library and the marked TODOs are implemented:
//   H0  ~= 2.2685e-18 s^-1
//   t_H ~= 4.4081e17 s  ~= 13.97 Gyr
//
// Build against the installed package (the README has the full commands):
//   cmake --install build/debug --prefix build/install
//   cmake -S examples -B build/examples -G Ninja -DCMAKE_PREFIX_PATH=$PWD/build/install
//   cmake --build build/examples
//   ./build/examples/hubble
//
// The CTest target `consumer_example_builds` performs install + configure +
// build automatically; running the binary is yours.

#include <iostream>

#include <quantity/io.hpp>
#include <quantity/quantity.hpp>
#include <quantity/units.hpp>

using namespace quantity;
using namespace quantity::literals;

int main() {
    // H0 = 70 km/s/Mpc. Building the expression from units lets the dimension
    // algebra do the work: Length / (Time * Length) = 1 / Time = Frequency.
    const auto h0 = 70.0_km / (1.0_s * 3.0856775814913673e22_m);

    // YOUR TASK: compute the Hubble time t_H = 1 / H0 and print it, then
    // replace the placeholder line at the bottom of main().
    //   * `1.0 / h0` inverts the dimension to Time.
    //   * `to_string(q)` (or `std::cout << q`) formats a quantity in SI base
    //     units: h0 -> "... s^-1", t_H -> "... s".
    //   * `t_H.in<Year>()` converts the value to Julian years; divide by 1e9
    //     for gigayears.
    // Expected output is in the comment at the top of this file.

    std::cout << "TODO: finish examples/hubble.cpp (see the comments above)\n";
    (void)h0;
    return 0;
}
