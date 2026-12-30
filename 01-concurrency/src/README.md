# src/

This module is **header-only at Level 1**: `BoundedQueue<T>` and `ThreadPool::submit<F, Args...>` are templates, so the implementation lives in `include/workpool/`. The `.cpp` files in `tests/` are the spec (the autograder).

Non-template implementation files — if you split something out later (e.g. `parfarm.cpp`, benchmark drivers) — go here.
