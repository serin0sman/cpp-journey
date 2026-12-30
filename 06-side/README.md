# SIDE — `minihttpd` (optional)

*Capstone: sockets + parser + concurrency integration · scaffold level 4 (free design) · optional · status: **not started***

**Sequence:** Module 06 of 06 — assumes modules 01–06; optional.

**Assignment sheet:** [docs/assignment.pdf](docs/assignment.pdf) · **Skills index:** [../docs/skills-index.pdf](../docs/skills-index.pdf)

> **Driving question:** Can a small HTTP server built from my own parser, pool, and allocator survive malformed requests, concurrent clients, and fuzzing while staying fast?

## Scope

- TCP accept; HTTP/1.1 request parsing (method, target, headers, body); responses; keep-alive
- Static files + JSON endpoint; JSON config; thread-per-connection first, optionally epoll
- Tests via raw sockets and `curl`; fuzz the request parser; concurrent-client stress

## Done when

- Files and a `/health` JSON endpoint are correct under malformed requests
- Parser fuzz-clean; bounded memory under load
- Reproducible benchmark (requests/s, p50/p99 latency); CI green

Alternatively, any of the side-quest projects (sockets, parsers, allocators, compilers, embedded, data-oriented design, graphics/audio) can be chosen as this module's project.
