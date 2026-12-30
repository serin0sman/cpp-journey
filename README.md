# Cpp Journey

One monorepo for the C++ skill-tree journey: six modules in cumulative order, each a self-contained capstone project with its own `include/`, `src/`, `tests/`, `benchmarks/` and `docs/`.

The roadmap itself (skill tree, statuses, quests) is kept separately in a private planning repo — this repo is the code.

## Modules & cumulative order

**01 CORE → 02 TOOLS → 03 MACHINE → 04 CONCURRENCY → 05 DOMAIN → 06 SIDE** (optional).

The numbering is **cumulative**: **capstone N assumes only modules 01–0N** — no prerequisite comes from a later module. A capstone may still earn skill nodes from other branches (they are earned, not assumed).

**Scaffold level is a property of each capstone, not its number.** The guided scaffold (stubs + failing tests + presets) sits at `04-concurrency`, built as the on-ramp for the current level. If you start from scratch, begin at `01-core`; if you already have the CORE/TOOLS/MACHINE basics, enter at `04-concurrency`.

| # | Module | Capstone | What it is | Scaffold | Status |
|---|---|---|---|---|---|
| 01 | [`01-core/`](01-core/README.md) | `quantity` | compile-time SI units & dimensional analysis | free (4) | not started |
| 02 | [`02-tools/`](02-tools/README.md) | `benchlab` | benchmark runner + statistical regression detector | spec'd (2) | not started |
| 03 | [`03-machine/`](03-machine/README.md) | `minigemm` | cache-blocked SIMD matrix multiply + roofline | oracle (3) | not started |
| 04 | [`04-concurrency/`](04-concurrency/README.md) | `workpool` + `parfarm` | bounded queue, thread pool, lock-free ring buffer, parallel job runner | guided (1) | **active** — Level 1 scaffold, 18 failing tests |
| 05 | [`05-domain/`](05-domain/README.md) | `nbody` | validated N-body integrator | free (4) | not started |
| 06 | [`06-side/`](06-side/README.md) | `minihttpd` (optional) | sockets + parser + pool | free (4) | not started |

## Assignments

Each module has a written assignment sheet (LaTeX source → PDF) in its `docs/` folder: brief, deliverables, requirements, milestones, acceptance criteria and a cumulative skills index of what to know before starting.

- **[Skills index & prerequisite map](docs/skills-index.pdf)** — read this first: the cumulative route, required/helpful skills per module, and the full node index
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
├── include/<project>/  # public headers
├── src/                # implementation (.cpp) where needed
├── tests/              # acceptance tests (the autograder)
├── benchmarks/         # performance work
└── docs/               # assignment.pdf (task sheet), decisions and notes
```

Each module is a self-contained CMake project: build and test from inside the module folder. Scaffolding fades along the route you take: the guided scaffold is `04-concurrency`, then `02-tools` (spec'd), `03-machine` (oracle), and the free-design capstones `01-core`, `05-domain`, `06-side`.

## Build and test the active module

```sh
cd 04-concurrency
cmake --preset debug
cmake --build --preset debug
ctest --preset debug --output-on-failure   # 18 failures = the assignment
```

In VS Code, open the module folder (`04-concurrency/`) so CMake Tools and clangd see its `CMakeLists.txt`; open `Cpp-Journey/` when you want to browse all modules.

## Current focus

**CONCURRENCY — Level 1:** implement `BoundedQueue<T>` and `ThreadPool` in `04-concurrency/include/workpool/` until all 18 tests pass in debug, release, ASan/UBSan and TSan.
