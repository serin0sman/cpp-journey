# benchmarks/

Not scaffolded at Level 1. The assignment's zero-cost requirement (R6) is structural — a
`Quantity<Dim, Rep>` stores only a `Rep`, dimensions live in the type, and the operators are
plain arithmetic on `value()`. Two quick ways to check that claim yourself:

1. **Static evidence (cheap, deterministic).**
   - `static_assert(sizeof(Quantity<Length>) == sizeof(double));`
   - `static_assert(std::is_trivially_copyable_v<Quantity<Length>>);`
   - Compile a small function with `-O2 -S` and read the assembly, e.g.

     ```cpp
     Quantity<Length> add(Quantity<Length> a, Quantity<Length> b) { return a + b; }
     ```

     and compare it with the same function on `double`.
2. **A careful micro-benchmark (more work, easy to fool yourself).**
   - Sum a large array of quantities vs. an array of doubles, with the result consumed so the
     optimizer cannot delete the loop.
   - Multiple repetitions, warm-up, report median and spread; check the compiler did not
     vectorize one loop and not the other differently.
   - Module 02 (TOOLS, `benchlab`) turns this into a proper experiment; until then, treat any
     number as indicative and write down what you measured and how.

There is no harness here on purpose: this is a craft check, not a deliverable. If you add a
benchmark, put it in this directory and record the method and result in `docs/decisions.md`
and (briefly) in the README.
