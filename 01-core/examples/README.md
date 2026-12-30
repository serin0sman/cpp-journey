# examples/

A standalone consumer of the installed `quantity` package — deliberately a
separate CMake project so packaging bugs show up before submission.

- `hubble.cpp` — computes the Hubble time in SI units from `H0 = 70 km/s/Mpc`
  using `_km`, `_s`, `_m`, dimension-composing arithmetic, `in<Year>()` and
  `to_string`. The formula call is in place; the two marked steps (compute
  `t_H = 1 / H0` and print the results) are yours.
- `CMakeLists.txt` — `find_package(quantity CONFIG REQUIRED)` and links
  `quantity::quantity`. It sets no include paths and knows nothing about
  `01-core/include`; that is the point.

## Build and run by hand

From `01-core/`:

```sh
cmake --preset debug
cmake --build --preset debug

# 1. install the built package into a scratch prefix
cmake --install build/debug --prefix build/install

# 2. configure + build the consumer against the installed package only
cmake -S examples -B build/examples -G Ninja \
      -DCMAKE_PREFIX_PATH="$PWD/build/install"
cmake --build build/examples

# 3. run it (prints a TODO line until you finish the example)
./build/examples/hubble
```

The same install/configure/build sequence runs automatically as the CTest test
`consumer_example_builds` (see `tests/run_consumer_test.py`), which uses a
scratch prefix under `build/<preset>/consumer/`. It builds the example but
does not run it; add your own check or run it by hand.

For ASan/TSan presets the consumer test passes the matching sanitizer flags to
the consumer build, so the installed static library and the example link
cleanly.
