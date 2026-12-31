# Cpp Journey

One monorepo for the C++ skill-tree journey: six modules in cumulative order, each a self-contained capstone project with its own `include/`, `src/`, `tests/`, `benchmarks/` and `docs/`.

The roadmap itself (skill tree, statuses, quests) is kept separately in a private planning repo — this repo is the code.

## How each module works

For someone who can already program and knows basic data structures, but is new to C++. Every module has two steps:

1. **Learn:** work through its `lessons/` in order. Short reading, then exercises checked by tests.
2. **Build:** write its capstone, in the order given by `docs/STAGES.md`.

Module N builds on everything in modules 01 to N-1.

Before the first lesson, read [how to learn with this course](docs/HOW-TO-LEARN.md).

## Modules & cumulative order

**01 CORE → 02 TOOLS → 03 MACHINE → 04 CONCURRENCY → 05 DOMAIN → 06 SIDE** (optional).

The numbering is **cumulative**: **capstone N assumes only modules 01–0N** — no prerequisite comes from a later module. A capstone may still earn skill nodes from other branches (they are earned, not assumed).

Scaffold levels fade along that order — each module gives you less and expects more design:

- **01 — guided:** API contracts + implementation stubs + acceptance tests (unit + compile-fail) + presets + example
- **02 — spec'd:** CLI/output schema + deterministic acceptance tests + presets; no internals
- **03 — oracle:** correctness oracle + benchmark harness + thresholds; no API/kernels
- **04 — contract:** public API declarations + behaviour contracts + acceptance tests + presets; implementation blank
- **05/06 — free:** question and definition of done only

| # | Module | Capstone | What it is | Scaffold | Status |
|---|---|---|---|---|---|
| 01 | [`01-core/`](01-core/README.md) | `quantity` | compile-time SI units & dimensional analysis | guided (1) | **active** — Level 1 scaffold |
| 02 | [`02-tools/`](02-tools/README.md) | `benchlab` | benchmark runner + statistical regression detector | spec'd (2) | not started |
| 03 | [`03-machine/`](03-machine/README.md) | `minigemm` | cache-blocked SIMD matrix multiply + roofline | oracle (3) | not started |
| 04 | [`04-concurrency/`](04-concurrency/README.md) | `workpool` + `parfarm` | bounded queue, thread pool, lock-free ring buffer, parallel job runner | contract (4) | not started |
| 05 | [`05-domain/`](05-domain/README.md) | `nbody` | validated N-body integrator | free (5) | not started |
| 06 | [`06-side/`](06-side/README.md) | `minihttpd` (optional) | sockets + parser + pool | free (5) | not started |

Start at **[`01-core/lessons/`](01-core/lessons/README.md)**.

## Assignments

Each module has a written assignment sheet (LaTeX source → PDF) in its `docs/` folder: brief, deliverables, requirements, milestones, acceptance criteria and a cumulative skills index of what to know before starting.

- [01 · Core — `quantity`](01-core/docs/assignment.pdf)
- [02 · Tools — `benchlab`](02-tools/docs/assignment.pdf)
- [03 · Machine — `minigemm`](03-machine/docs/assignment.pdf)
- [04 · Concurrency — `workpool` + `parfarm`](04-concurrency/docs/assignment.pdf)
- [05 · Domain — `nbody`](05-domain/docs/assignment.pdf)
- [06 · Side — `minihttpd` (optional)](06-side/docs/assignment.pdf)

The `.tex` sources and the shared style (`docs/tex/assignment-style.tex`) sit next to the PDFs; rebuild everything with `tools/build_docs.sh` (needs `pdflatex`).

## Per-module layout

```
<module>/
├── README.md           # driving question, scope, definition of done
├── lessons/            # step 1: lessons and exercises
├── include/<project>/  # public headers
├── src/                # implementation (.cpp) where needed
├── tests/              # acceptance tests (the autograder)
├── benchmarks/         # performance work
└── docs/               # assignment.pdf (task sheet), STAGES.md, decisions and notes
```

Each module is a self-contained CMake project: build and test from inside the module folder. Scaffolding fades along the order: `01-core` is guided, then `02-tools` is spec'd, `03-machine` is oracle-based, `04-concurrency` gives the contract and tests only, and `05-domain` / `06-side` are free design.

## Build and test a capstone

Lesson commands are in each `lessons/README.md`. For the capstone:

```sh
cd 01-core
cmake --preset debug
cmake --build --preset debug
ctest --preset debug --output-on-failure   # fails until the TODO stubs are implemented
```

In VS Code, open the module folder (`01-core/`) so CMake Tools and clangd see its `CMakeLists.txt`; open `Cpp-Journey/` when you want to browse all modules.

## Current focus

**CORE:** the [01-core lessons](01-core/lessons/README.md), then the `quantity` capstone until the unit and compile-fail acceptance suites pass.
