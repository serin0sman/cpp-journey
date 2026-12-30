# src/

The public API is **header-only**: `BoundedQueue<T>` and `ThreadPool::submit<F, Args...>` are templates, so their definitions must be visible to the tests — keep them in `include/workpool/` (or in an `.ipp` included there). The `.cpp` files in `tests/` are the spec (the autograder).

Non-template implementation files — if you split something out later (e.g. `parfarm.cpp`, benchmark drivers) — go here, and add them to `CMakeLists.txt`.
