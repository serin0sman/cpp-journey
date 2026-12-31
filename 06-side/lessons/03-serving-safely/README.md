# 03. Serving safely

**Book:** read *A Tour of C++* (3rd ed.) §11.9 first. The lesson adds what you need beyond it.
Book: A Tour of C++ (3rd ed) §11.9 (file system) · Builds on: 01-core L07; 02-tools L03, L05; L01 · Prepares: capstone stages S4, S6

## Coming from other languages
- `root / name` is only text joining. `..` climbs out, an absolute `name` **replaces** `root`,
  and a symlink can point anywhere. Canonicalise (resolve all of these) **before** opening,
  then check the result, component by component: `/a/bc` is not inside `/a/b`.
- `std::filesystem` calls throw on failure; the overloads taking `std::error_code&` do not.
- A blocking `recv` waits forever on a silent client. `poll` waits with a limit.
- A signal handler may run between any two instructions. Only async-signal-safe calls
  (`man 7 signal-safety`) and `volatile std::sig_atomic_t` or lock-free atomics: no
  streams, no allocation, no locks (an atomic is lock-free if `is_always_lock_free`).
- `::write` is on that safe list. A failing call in a handler overwrites `errno`, which the
  interrupted code may be about to read: save it on entry and restore it before returning.
- To stop a server cleanly, the handler only **says** stop; the main loop does the work.

## Syntax you need
```cpp
namespace fs = std::filesystem;
std::error_code ec;
fs::path real = fs::canonical(dir / "x", ec);      // resolves . .. and symlinks; must exist
for (const fs::path& part : real) { }              // one component at a time
bool file = fs::is_regular_file(dir / "y", ec);    // false for folders and missing names
std::ifstream in(real, std::ios::binary);

pollfd p[2] = {{fd_a, POLLIN, 0}, {fd_b, POLLIN, 0}};   // <poll.h>
int n = ::poll(p, 2, 250);                         // milliseconds; 0 = timed out; -1 = errno
if (p[0].revents & (POLLIN | POLLHUP)) { }
// revents may also hold POLLERR or POLLNVAL (bad descriptor) without your asking

void on_hup(int);                                  // a handler: plain function, no captures
struct sigaction sa{};                             // <csignal>
sa.sa_handler = on_hup;
::sigemptyset(&sa.sa_mask);
::sigaction(SIGHUP, &sa, nullptr);
```
`{}` leaves `sa_flags` at 0: the handler stays installed after it runs (no `SA_RESETHAND`),
and a blocked `recv` or `accept` fails with `EINTR` instead of restarting (no `SA_RESTART`).

`poll` does not say how long it waited. If you call it again after `EINTR`, work out the time
still left from a `std::chrono::steady_clock` deadline (02-tools L05).

## Exercises (in `exercises.hpp`, easiest first)
The setting is a flat "drop box" folder and a byte pipe, not a web server.
1. `is_plain_name`: is this one harmless file name?
2. `read_note`: read a file from the box without ever leaving it (`std::filesystem`).
3. `wait_for`: wait for data, a stop signal or a timeout (`poll`).
4. `notify_on`: turn a signal into a byte on a descriptor (`sigaction`).
5. `pump`: a receive loop that ends for a stated reason (uses ex3).

## Notes for the capstone (background, nothing to do here)
- Status codes: 200 OK, 400 malformed, 404 missing, 405 method not allowed (send `Allow`),
  413 body too large, 431 headers too large, 500 your fault.
- `Content-Length` is the body's size in **bytes**. `Content-Type` is a MIME type chosen by
  extension: `text/html`, `text/css`, `text/javascript`, `application/json`, `image/png`;
  unknown: `application/octet-stream`.
- Decode `%xx` escapes (`%2e%2e` is `..`) **before** the path check, never after.
- Error bodies must not contain filesystem paths, `errno` text or `what()` strings. Log those.
- A check followed by an open can be raced; see `man 2 openat2` for the airtight version.
- Strict JSON config and JSON responses: reuse the JSON work from module 02 (`benchlab`).

## Run
From `06-side/lessons`:
```sh
cmake --preset debug && cmake --build --preset debug --target lesson03 && ctest --preset debug -L L03
```

## Check yourself
1. Why check the canonical path instead of searching the request for `..`?
2. Why must a signal handler not print a message with `std::cout`?
3. What can an idle client cost a thread-per-connection server without timeouts?
