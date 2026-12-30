# TOOLS — `benchlab`

*Capstone: benchmark runner + statistical regression detector · scaffold level 2 (spec + acceptance tests) · status: **not started***

**Sequence:** Module 02 of 06 — assumes modules 01–02.

**Assignment sheet:** [docs/assignment.pdf](docs/assignment.pdf) · **Skills index:** [../docs/skills-index.pdf](../docs/skills-index.pdf)

> **Driving question:** Can one command decide, with a stated confidence, whether a code change is a real performance regression rather than noise — and gate CI on that answer?

## Scope

- Case definitions, warmup, adaptive repetitions, per-case measurement
- Median/MAD/IQR + bootstrap confidence interval
- Baseline storage; change detection with effect size and a statistical test
- JSON + Markdown report; non-zero exit on a real regression
- Fuzz the config parser

## Done when

- Reliably detects a planted 10% regression; does not flag a 1% noise change
- Fuzz-clean parser; unit tests for the statistics; sanitizers + clang-tidy clean
- CI matrix green; report reproducible by another user
- README compares it honestly with `hyperfine` and Google Benchmark

Scaffold when this module starts: driving question, CLI/output schema, acceptance tests, empty repo.
