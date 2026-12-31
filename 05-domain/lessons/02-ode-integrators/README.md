# 02. ODE integrators
Book: A Tour of C++ (3rd ed) §17.2, §17.9 (integrators are not in the book) · Builds on: L01, 01-core L10, L11 · Prepares: stages 2–5

## Coming from other languages
- A function passed as an argument is usually a template parameter. The template body goes in the header.
- A small `struct` passed by value is a cheap copy; the caller's object is not changed.
- `int` to `double` converts silently. Where digits can be lost (`double` to `int`, `std::size_t` to
  `double`), `-Wconversion` wants a `static_cast`.

## Syntax you need
```cpp
template <typename Visit>
void each_floor(int floors, Visit visit) { visit(floors); }
each_floor(3, [&total](int f) { total += f; });
struct Lamp { double watts{0.0}; bool on{false}; };
Lamp dimmed(Lamp lamp);                       // returns a modified copy
double t = 2.0 * std::numbers::pi;            // <numbers>
double r = std::log2(8.0) + std::hypot(3.0, 4.0);   // <cmath>
```

## Physics primer (the capstone assumes this)
**Harmonic oscillator** (this lesson's exercises), unit mass, `x'' = -omega^2 x`, `v = x'`: energy per
unit mass is kinetic `v^2 / 2` plus potential `omega^2 x^2 / 2`. The exact motion conserves it.

**Gravity.** Body j pulls body i with `F = G m_i m_j (r_j - r_i) / |r_j - r_i|^3`; forces on the pair
are equal and opposite, and the pulls on one body add.

**Softening.** As two points meet the force diverges. Plummer softening replaces `|r_j - r_i|^2` by
`|r_j - r_i|^2 + eps^2` in the denominators only: the force divides by that to the power 3/2, the
potential by its square root, and the vector `(r_j - r_i)` on top is unchanged. Soften both
consistently, or energy is not conserved.

**Energy.** Kinetic `K = sum ½ m_i |v_i|^2`. Potential `U = -sum over pairs (i<j) of G m_i m_j / r_ij`
(softened: `sqrt(r_ij^2 + eps^2)`). `E = K + U` is constant. Measured in the centre-of-mass frame
(`P = 0`), a bound system has `E < 0`.

**Momentum** `P = sum m_i v_i` and **angular momentum** `L = sum m_i (r_i × v_i)` are constant for an
isolated system. With `P = 0` the centre of mass stays still.

**Two-body orbit** (no softening). The separation `r = r_2 - r_1` moves like one body around `mu = G (m_1 + m_2)`.
Semi-major axis `a`: period `T = 2π sqrt(a^3/mu)`; speed from vis-viva `v^2 = mu (2/r - 1/a)`; circular
orbit `v = sqrt(mu/r)`. About the centre of mass, `r_1 = -(m_2/M) r` and `r_2 = (m_1/M) r`, where
`M = m_1 + m_2`. An
eccentric orbit's position at time t comes from Kepler's equation `M = E - e sin E` (solve numerically
for E; here E is the eccentric anomaly, not the energy, and M is the mean anomaly, not the total
mass: it grows uniformly in time).

**Integrators.** Euler has order 1 and its energy drifts steadily. Leapfrog is order 2, time
reversible and symplectic: its energy error oscillates but stays bounded, as long as `dt` is small
enough (for the oscillator `omega dt < 2`; beyond that it blows up).

## Exercises (the oscillator `x'' = -omega^2 x`; edit `exercises.cpp` and, for 4–5, `exercises.hpp`)
1. `energy` per unit mass.
2. `euler_step`: explicit (forward) Euler.
3. `leapfrog_step`: the kick–drift–kick (velocity-Verlet) form. Look it up.
4. `integrate`: a template taking the stepper as a callable.
5. `max_energy_drift`: largest relative energy error seen along a run.
6. `observed_order`: convergence order from the errors at `dt` and `dt/2` (uses 01-core L07).

## Run
From `05-domain/lessons`:
```sh
cmake --preset debug && cmake --build --preset debug --target lesson02 && ctest --preset debug -L L02
```

## Check yourself
1. If halving `dt` divides the error by 4, what is the order?
2. Why can a lower-order symplectic method beat a higher-order one over very long runs?
3. When does making `dt` smaller make the answer worse?
