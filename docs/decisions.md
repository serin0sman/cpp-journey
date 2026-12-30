# Design decisions — workpool

Fill this in as you go. For each decision: what you chose, what you rejected, why. This is the part a grade or an interviewer really probes.

## BoundedQueue

- **Synchronization:** one condition variable or two? What does each waiter check before waiting? Why is the wait wrapped in a loop?
- **Storage:** `std::deque`, ring buffer, something else? Why?
- **Close semantics:** what happens to blocked `push()` and blocked `pop()` when `close()` runs? What happens to values already queued?
- **Value movement:** how does `T` get from the caller into storage and back out? What happens to the argument when `push()` fails because the queue is closed or full?
- **Concurrency:** which methods take the lock, and could `size()` / `capacity()` / `closed()` be made lock-free later?

## ThreadPool

- **Task representation:** how do you store a move-only callable and its arguments? What does each worker execute?
- **Shutdown order:** what must `shutdown()` do, in what order — stop accepting, wake workers, drain the queue, join? What if workers are blocked on an empty queue?
- **Destructor:** why is the destructor's shutdown not allowed to throw? What member destruction order matters, and why?
- **Exceptions:** where is a task exception caught, and how does it reach `future::get()`? What happens to the worker afterwards?
- **Submit-after-shutdown:** throwing `std::runtime_error` — is that the best choice? What would return-a-failed-future cost the caller?
- **`worker_count()`:** what does it return before/after shutdown?

## Benchmarks (week 3 — not scaffolded)

- What will you measure: submit overhead vs task size, throughput vs thread count, queue contention, false sharing?
- What is the baseline, how many repetitions, how will you separate signal from noise?

## Notes on the tests

- If you changed a test, record what and why here. Changing a test is a design decision.

