# benchmarks/

The provided benchmark harness is `harness/minigemm_bench.cpp` (binary `minigemm_bench`), run
from the module root, e.g.:

```sh
./build/release/minigemm_bench --candidate student --json build/release/bench.json
```

Keep durable measurements and notes here: benchmark JSON reports you want in git, `perf stat`
logs, the roofline calculation/table, and OpenBLAS/Eigen comparison scripts and conditions.
For a clean `perf` run, measure one variant with the gate disabled:

```sh
perf stat -e cycles,instructions,cache-misses,branch-misses -- \
  ./build/release/minigemm_bench --candidate student --variant simd --no-gate \
  --sizes 512 --warmup 0 --reps 1
```

Those counters cover the whole process, setup included; `docs/SCAFFOLD.md` §6.4 shows how to
isolate the kernel. The bench pins itself (`--core`), which overrides `taskset` (§4.2).

State the machine, core, build type and versions with every number you keep.
