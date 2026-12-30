# DOMAIN — `nbody`

*Capstone: validated N-body integrator · scaffold level 4 (free design) · status: **not started***

**Sequence:** Module 05 of 06 — assumes modules 01–05.

**Assignment sheet:** [docs/assignment.pdf](docs/assignment.pdf) · **Skills index:** [../docs/skills-index.pdf](../docs/skills-index.pdf)

> **Driving question:** Does my N-body code agree with physics I can check independently — Kepler orbit, conservation laws, and the predicted convergence order — before I make it fast?

## Scope

- Particle state; direct O(N²) forces (optional Barnes–Hut); leapfrog/velocity-Verlet
- Diagnostics for energy, momentum, angular momentum; CSV/JSON initial conditions and trajectories
- Validation tests (two-body orbit vs analytic, energy drift ~dt², measured convergence order)
- Deterministic reproducibility; OpenMP threading; short physics report

## Done when

- Measured convergence order matches theory within tolerance
- Conservation holds at the expected order; a run is reproducible from its manifest
- Scaling table on 1–16 cores; tests and CI green; report readable by a physicist

No scaffold is provided for this module: model, integrator, I/O and validation plan are yours.
