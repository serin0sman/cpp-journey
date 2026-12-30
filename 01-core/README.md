# CORE — `quantity`

*Capstone: compile-time SI units & dimensional analysis · scaffold level 4 (free design) · status: **not started***

**Sequence:** Module 01 of 06 — cumulative start: assumes module 01 only.

**Assignment sheet:** [docs/assignment.pdf](docs/assignment.pdf) · **Skills index:** [../docs/skills-index.pdf](../docs/skills-index.pdf)

> **Driving question:** Can I make physical units part of the type system — so `3.0_m / 2.0_s` is a velocity, adding a length to it is a compile error with a readable message, and valid code pays zero runtime cost?

## Scope

- Dimension algebra with integer exponents and `std::ratio` scale factors; ~20 SI units and 8 derived dimensions
- User-defined literals (`_m`, `_s`, `_kg`, …), arithmetic, explicit conversions
- `parse_quantity("9.81 m/s^2")` with a defined error policy (`std::expected` or exceptions)
- Compile-fail tests, a consumer example, a CMake package

## Done when

- 90%+ tested; compile-fail tests pass; conversions round-trip within tolerance
- A consumer project builds against the installed package
- README shows two example error messages and how to read them

No scaffold is provided for this module: API design, architecture and tests are yours. Suggested layout: `include/quantity/`, `src/`, `tests/`, `benchmarks/`, `docs/`.
