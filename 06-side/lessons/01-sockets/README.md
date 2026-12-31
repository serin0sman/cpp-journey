# 01. Sockets
Book: not covered by A Tour of C++; see `man 7 socket`, `man 7 tcp`, `man 7 ip`, and `man 2` of each call · Builds on: 01-core L07, L08, L09, L10, L11; 02-tools L05 · Prepares: capstone stage S1

## Coming from other languages
- A socket is a bare `int` file descriptor. Nothing closes it for you: wrap it (RAII).
- Calls report failure by returning `-1` and setting `errno`. No exception is thrown.
  Read `errno` at once; the next library call may overwrite it.
- TCP is a byte stream, not messages. One `send` may take only part of your data, and one
  `recv` may return part of a message or two of them. `recv` returning `0` means EOF.
- **Temporary** errors: `EINTR` (a signal interrupted the call: call again), `EAGAIN` /
  `EWOULDBLOCK` (not ready now, or a socket timeout; on Linux they are the same number).
  **Peer gone:** `EPIPE`, `ECONNRESET` (drop this connection, keep the server). Treat the
  rest as fatal in this lesson, but a real server also meets harmless ones, such as
  `ECONNABORTED` or `EMFILE` (out of descriptors) from `accept` (`man 2 accept`).
- Writing to a closed peer also raises `SIGPIPE`, which **kills the process** by default.
  Pass `MSG_NOSIGNAL` to `send` to get just the `EPIPE`. Over TCP the first `send` after
  the peer closed can still succeed.
- A restarted server can fail to `bind` while old connections are in `TIME_WAIT`:
  set `SO_REUSEADDR` before `bind`.

## Syntax you need
```cpp
#include <sys/socket.h>   // socket bind listen accept connect send recv setsockopt
#include <netinet/in.h>   // sockaddr_in htons htonl ntohs INADDR_LOOPBACK
#include <unistd.h>       // close

int s = ::socket(AF_INET, SOCK_STREAM, 0);        // :: means the global (C) function
int on = 1;
::setsockopt(s, SOL_SOCKET, SO_KEEPALIVE, &on, sizeof on);

sockaddr_in a{};                                   // {} zeroes it
a.sin_family = AF_INET;
a.sin_port = htons(8080);                          // network byte order; bind with 0 = any free one
a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
// The C calls take a generic sockaddr*; you cast each family's struct to it:
::connect(s, reinterpret_cast<const sockaddr*>(&a), sizeof a);

throw std::system_error(errno, std::generic_category(), "socket");   // <system_error>
ssize_t n = ::send(s, data, size, MSG_NOSIGNAL);   // signed: -1 on error
```

Declarations of the server-side calls (each returns -1 on failure):
```cpp
int bind(int fd, const sockaddr* addr, socklen_t len);       // give the socket an address
int listen(int fd, int backlog);                             // backlog: connections that may queue
int accept(int fd, sockaddr* peer, socklen_t* len);          // new fd; nullptr, nullptr if unwanted
int getsockname(int fd, sockaddr* addr, socklen_t* len);     // len: in = room, out = size used
```

## Exercises (in `exercises.hpp`, easiest first)
1. `Fd`: a move-only owner of a descriptor (01-core L08, L09).
2. `classify`: sort an `errno` value into retry, wait, peer gone or fatal (`enum class`).
3. `write_all`: push every byte through a `send`-like callable that may take only some (L10).
4. `read_exact`: collect exactly `n` bytes from a `recv`-like callable (`std::optional`).
5. `listen_loopback`, `accept_one`: a TCP listener on 127.0.0.1 (uses ex1).
6. `shout`: answer one connection, using ex3 with lambdas (L11) around the real calls.

Exercises 3 and 4 take the callable as a parameter so tests can fake short and failed calls.

## Run
From `06-side/lessons`:
```sh
cmake --preset debug && cmake --build --preset debug --target lesson01 && ctest --preset debug -L L01
```
Then once with `asan` in place of `debug`.

## Check yourself
1. Why must a moved-from descriptor owner not keep the old number?
2. What differs between `recv` returning `0` and returning `-1`?
3. Why is one successful `send` not enough proof that the whole buffer left?
