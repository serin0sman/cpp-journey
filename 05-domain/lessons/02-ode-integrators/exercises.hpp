#pragma once
// Lesson 02: integrators for the harmonic oscillator x'' = -omega^2 x.

#include <stdexcept>

struct Oscillator {
    double x{0.0};
    double v{0.0};
};

// Exercise 1. Energy per unit mass: kinetic plus potential.
double energy(Oscillator state, double omega);

// Exercise 2. One explicit Euler step of length dt.
Oscillator euler_step(Oscillator state, double omega, double dt);

// Exercise 3. One kick-drift-kick leapfrog (velocity-Verlet) step.
Oscillator leapfrog_step(Oscillator state, double omega, double dt);

// Exercise 4. Apply step(state, omega, dt) `steps` times; return the last state.
template <typename Step>
Oscillator integrate(Oscillator /*start*/, double /*omega*/, double /*dt*/, int /*steps*/,
                     Step /*step*/) {
    // YOUR TASK:
    throw std::logic_error("TODO: integrate");
}

// Exercise 5. The largest |E - E0| / E0 over the start and every one of the
// `steps` states after it. E0 is the starting energy (never zero).
template <typename Step>
double max_energy_drift(Oscillator /*start*/, double /*omega*/, double /*dt*/, int /*steps*/,
                        Step /*step*/) {
    // YOUR TASK:
    throw std::logic_error("TODO: max_energy_drift");
}

// Exercise 6. The order p, assuming error is proportional to dt^p, from the
// error at some dt and the error at dt/2. Throws std::invalid_argument unless
// both errors are positive.
double observed_order(double error_at_dt, double error_at_half_dt);
