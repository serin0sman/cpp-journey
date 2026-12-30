# MACHINE — `minigemm`

*Capstone: cache-blocked, SIMD, threaded matrix multiply with a roofline story · scaffold level 3 (oracle + bench harness) · status: **not started***

**Sequence:** Module 03 of 06 — assumes modules 01–03.

**Assignment sheet:** [docs/assignment.pdf](docs/assignment.pdf) · **Skills index:** [../docs/skills-index.pdf](../docs/skills-index.pdf)

> **Driving question:** How close to this machine's peak GFLOP/s can I push my own matrix multiply, and can I account for every remaining factor with a roofline, benchmarks, and the generated assembly?

## Scope

- Correct `C = A*B` for `float`/`double` across edge sizes (0, odd, non-square)
- Naive → cache-blocked → packed/SIMD microkernel (AVX-512 + scalar fallback) → threaded
- Benchmark suite, `perf` counters, roofline analysis, assembly inspection

## Done when

- Matches a reference implementation within tolerance across sizes
- Builds and runs on a non-AVX-512 machine
- Reproducible GFLOP/s table with spread; scaling to 16 threads
- You can point at the assembly and name the FMAs, spills and blocking

Scaffold when this module starts: correctness oracle, benchmark harness, acceptance thresholds.
