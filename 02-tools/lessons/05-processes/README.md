# 05. Processes
Book: A Tour of C++ (3rd ed) §6.3 (RAII), §16.2; processes are not in the book: man fork(2), execvp(3), pipe(2), dup2(2), waitpid(2), poll(2), kill(2), signal(7) · Builds on: core L07, L08, L09 · Prepares: benchlab's subprocess runner

## Coming from other languages
- No `subprocess.run`. You fork a copy of your program, rewire its descriptors, then replace it with `execvp`.
- After `fork` two processes run the same code. The child must end with `_exit` (or exec), never return.
- A pipe reports end of file only when **every** write end is closed, including copies you forgot.
- A pipe holds about 64 KiB. Waiting for a child that is blocked writing to you deadlocks.
- `read` and `write` may transfer less than asked; `-1` with `errno == EINTR` means try again.
- Writing to a pipe with no reader raises `SIGPIPE`, which kills you by default.

## Syntax you need
```cpp
int ends[2];  ::pipe2(ends, O_CLOEXEC);        // <fcntl.h>, <unistd.h>: 0 read, 1 write
pid_t pid = ::fork();                          // 0 in the child, the child's id in the parent
::dup2(ends[1], STDOUT_FILENO);                // the copy stays open across exec
std::vector<char*> argv{name.data(), nullptr};
::execvp(argv[0], argv.data());                // returns only on failure
::_exit(1);

int status = 0;  ::waitpid(pid, &status, 0);   // <sys/wait.h>; WNOHANG: do not block
WIFEXITED(status);  WEXITSTATUS(status);  WIFSIGNALED(status);  WTERMSIG(status);
::kill(pid, SIGTERM);                          // <signal.h>
pollfd p{fd, POLLIN, 0};  ::poll(&p, 1, 250);  // <poll.h>: milliseconds; look at p.revents
::signal(SIGPIPE, SIG_IGN);                    // write now fails with EPIPE instead of killing you
auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
throw std::system_error(errno, std::generic_category(), "fork");     // <system_error>
```
In a child before exec: `::chdir(dir)`, `::setenv(name, value, 1)`; `environ` lists the variables.
`execvp` searches the `PATH` of the environment it runs in. Its `argv` holds `char*`, not `const char*`:
copy strings you received as `const` and point into your copies. An ignored signal stays ignored across
exec, so give `SIGPIPE` back its default (`SIG_DFL`) in the child.

**Reading `poll`.** `revents` can report more than you asked for: `POLLHUP` (all writers gone, often
without `POLLIN`), `POLLERR`, `POLLNVAL` (not an open descriptor). A `read` after `POLLIN` or
`POLLHUP` does not block; `0` means end of file. To serve several pipes: poll them all, do **one**
`read` on each that is ready, and drop one at end of file (`poll` skips a negative `fd`).

**Did exec happen?** Exit status 127 alone cannot tell. Open a second `O_CLOEXEC` pipe before forking:
a successful exec closes it, so the parent reads end of file; after a failed one the child writes
`errno` into it.

**Whole families.** A grandchild can keep a pipe open after the child dies. `setpgid(0, 0)` in the
child makes a group named after its pid; call `setpgid(pid, pid)` in the parent too, so the group
exists whichever runs first (`EACCES` there only means the child has already exec'd).
`kill(-pid, sig)` signals the whole group; `ESRCH` means nobody is left.

## Exercises
1. `Fd`: RAII and moves (core L08, L09).
2. `make_pipe`, `write_all`, `read_all`: partial transfers, `std::system_error`.
3. `run_in_child`: fork, `_exit`, decoding the wait status.
4. `drain`: several pipes at once with `poll`, under a `steady_clock` deadline.
5. `stop_child`: signals, `WNOHANG`, a `steady_clock` deadline.
6. `pipeline`: `dup2` and `execvp`, using 1 and 2. Think about who still holds each pipe end.

## Run
From `02-tools/lessons`:
```sh
cmake --preset debug && cmake --build --preset debug --target lesson05 && ctest --preset debug -L L05
```

## Check yourself
1. Why can a parent hang in `read` although the child has exited?
2. What is a zombie process, and what removes it?
3. `second` never sees end of file although `first` has exited. Who else can hold the write end?
