# Cpp Journey

One monorepo for the C++ skill-tree journey: six modules, each a self-contained capstone project with its own `include/`, `src/`, `tests/`, `benchmarks/` and `docs/`.

The roadmap itself (skill tree, capstone questions, acceptance criteria) is kept separately in a private planning repo — this repo is the code.

## Modules

Suggested order: **CONCURRENCY → TOOLS → MACHINE → CORE → DOMAIN → SIDE** (optional).

The folders are numbered in that order, so the active module is always `01-…` and the optional one is `06-…`:

| Order | Module | Capstone | What it is | Status |
|---|---|---|---|---|
| 1 | [`01-concurrency/`](01-concurrency/README.md) | `workpool` + `parfarm` | bounded queue, thread pool, lock-free ring buffer, parallel job runner | **active** — Level 1 scaffold, 18 failing tests |
| 2 | [`02-tools/`](02-tools/README.md) | `benchlab` | benchmark runner + statistical regression detector | not started |
| 3 | [`03-machine/`](03-machine/README.md) | `minigemm` | cache-blocked SIMD matrix multiply + roofline | not started |
| 4 | [`04-core/`](04-core/README.md) | `quantity` | compile-time SI units & dimensional analysis | not started |
| 5 | [`05-domain/`](05-domain/README.md) | `nbody` | validated N-body integrator | not started |
| — | [`06-side/`](06-side/README.md) | `minihttpd` (optional) | sockets + parser + pool | not started |

## Assignments

Each module has a written assignment sheet (LaTeX source → PDF) in its `docs/` folder: brief, deliverables, requirements, milestones, acceptance criteria and a skills index of what to know before starting.

- **[Skills index & prerequisite map](docs/skills-index.pdf)** — read this first: the route, required/helpful skills per module, and the full node index
- [01 · Concurrency — `workpool` + `parfarm`](01-concurrency/docs/assignment.pdf)
- [02 · Tools — `benchlab`](02-tools/docs/assignment.pdf)
- [03 · Machine — `minigemm`](03-machine/docs/assignment.pdf)
- [04 · Core — `quantity`](04-core/docs/assignment.pdf)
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

Each module is a self-contained CMake project: build and test from inside the module folder. Scaffolding fades as you go — `01-concurrency` starts with a full scaffold (stubs + failing tests + presets); later modules get less until you design the API, architecture and tests yourself.

## Build and test the active module

```sh
cd 01-concurrency
cmake --preset debug
cmake --build --preset debug
ctest --preset debug --output-on-failure   # 18 failures = the assignment
```

In VS Code, open the module folder (`01-concurrency/`) so CMake Tools and clangd see its `CMakeLists.txt`; open `Cpp-Journey/` when you want to browse all modules.

## Current focus

**CONCURRENCY — Level 1:** implement `BoundedQueue<T>` and `ThreadPool` in `01-concurrency/include/workpool/` until all 18 tests pass in debug, release, ASan/UBSan and TSan.
