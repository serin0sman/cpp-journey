# 02. Incremental parsing

**Book:** read *A Tour of C++* (3rd ed.) §10.3 first. The lesson adds what you need beyond it.
Book: A Tour of C++ (3rd ed) §10.3 (string views) · Builds on: 01-core L05, L07, L13; 02-tools L04; L01 · Prepares: capstone stages S2, S3

## Coming from other languages
- `recv` hands you arbitrary chunks. A parser must accept **any split**, even one byte at
  a time, and remember where it was. There is no generator or `await` to do that for you:
  keep the state in members.
- A `string_view` into a receive buffer dangles once the buffer is reused. Copy what you keep.
- "Need more" and "invalid" are different answers. Decide which as early as possible.
- Check a claimed length **before** reserving memory for it, and cap unterminated input.

## Syntax you need
```cpp
enum class Door { closed, opening, open };
switch (door_) {                      // -Wswitch warns if an enumerator is missing
    case Door::closed: door_ = Door::opening; break;
    case Door::opening: break;
    case Door::open: break;
}

std::size_t used = chunk.find(';');   // std::string::npos if absent
std::string_view head = chunk.substr(0, used);
chunk.remove_prefix(2);               // moves the view's start, copies nothing
text.erase(0, 4);                     // drops bytes from a std::string
```
Number parsing is `std::from_chars` (01-core L13): check both `ec` and `ptr`.

## Exercises (in `exercises.hpp`, easiest first)
The protocol is a toy, deliberately not HTTP: a frame is `<decimal length>\n<payload>`.
1. `parse_length`: a strict, bounded number (`std::from_chars`, `std::optional`).
2. `LineBuffer`: chunks in, whole lines out, with a length cap.
3. `FrameParser`: an explicit state machine (`enum class`) that says how much it consumed.
4. `drain`: several frames in one chunk (uses ex3).

## Primer: an HTTP/1.1 request (for the capstone, not for these exercises)
```
GET /notes/a.txt HTTP/1.1\r\n          request line: method, target, version
Host: localhost:8080\r\n               headers: Name: value
Content-Length: 5\r\n
\r\n                                   empty line ends the head
hello                                  body: exactly Content-Length bytes
```
- Lines end in CR LF. Header names are case-insensitive. Spaces and tabs around a value are
  not part of it (no other whitespace counts). HTTP/1.1 requires `Host`.
- Without `Content-Length` (or a transfer coding) a request has no body. Reject non-digits,
  conflicting repeats, and any `Transfer-Encoding` you do not implement.
- **Keep-alive** is the default in 1.1: the next request follows on the same connection, so
  leftover bytes matter. `Connection: close` ends it.
- Full rules: RFC 9112 (syntax) and RFC 9110 (meaning).

## Run
From `06-side/lessons`:
```sh
cmake --preset debug && cmake --build --preset debug --target lesson02 && ctest --preset debug -L L02
```

## Check yourself
1. Why can one `recv` not be assumed to hold one frame?
2. At which point can a parser first know that a frame is too large?
3. What goes wrong if a parser swallows bytes beyond the current frame?
