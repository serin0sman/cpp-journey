# minihttpd: stages

Do the three [lessons](../lessons/) first, then these stages in order. Requirement numbers
(R1 to R9; the constraints in R9 apply to every stage) refer to [assignment.pdf](assignment.pdf).

## Conventions
The capstone has no scaffold: you write `06-side/CMakeLists.txt`, and you give each test the
CTest label of its stage (`S1` to `S8`). With Catch2 the shape is
`catch_discover_tests(toy_tests PROPERTIES LABELS "S1")`; with a script it is
`set_tests_properties(toy_script PROPERTIES LABELS "S1")`. File names below are suggestions.

All commands run from the repository root. Build once, then run a stage's tests:
```sh
cmake -S 06-side -B 06-side/build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build 06-side/build
```
`--no-tests=error` makes a stage with no labelled test fail instead of passing silently.
Keep the earlier stages green (`ctest --test-dir 06-side/build` runs them all), and give
every socket test a CTest `TIMEOUT`. Tests use loopback or `socketpair` only, port 0.

"Under ASan/UBSan" means a second build directory (S6 shows the TSan one):
```sh
cmake -S 06-side -B 06-side/build/asan -G Ninja -DCMAKE_BUILD_TYPE=Debug \
      -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-sanitize-recover=all" \
      -DCMAKE_EXE_LINKER_FLAGS=-fsanitize=address,undefined
cmake --build 06-side/build/asan
ctest --test-dir 06-side/build/asan --output-on-failure
```

## S1. Listen, answer once, stop (R1)
- **Goal:** accept a connection, read the request, send one fixed valid response, exit cleanly
  on SIGINT/SIGTERM. A bare blocking `accept` does not notice a stop request reliably: wait on
  the listener and a stop descriptor together, and make the listener non-blocking
  (`man 2 accept`, NOTES: it can block even after `poll` reported it readable).
- **Revisit:** 06-01 (all); 06-03 ex3, ex4; 01-core 08 and 09.
- **Files:** `CMakeLists.txt`, `include/minihttpd/`, `src/main.cpp`, `src/net.cpp`, `tests/test_net.cpp`.
- **Run:** `ctest --test-dir 06-side/build -L '^S1$' --no-tests=error --output-on-failure`
- **Done when:** `curl -v` gets the response; a signal ends the process with status 0; a client
  that hangs up early does not kill it; no leaks under ASan.

## S2. Parse the request head (R2)
- **Goal:** an incremental parser for request line and headers, with no sockets in it. Write
  down your grammar and limits.
- **Revisit:** 06-02 (all, and the HTTP primer); 02-tools 04; 01-core 07 and 13.
- **Files:** `include/minihttpd/request_parser.hpp`, `src/request_parser.cpp`, `tests/test_parser.cpp`.
- **Run:** `ctest --test-dir 06-side/build -L '^S2$' --no-tests=error --output-on-failure`
- **Done when:** every split point of a request gives the same result; "need more", "bad"
  (400) and "too large" (431) are distinct; limits apply before memory grows.

## S3. Bodies, responses, keep-alive (R2, R3)
- **Goal:** `Content-Length` bodies, response writing, several requests on one connection.
- **Revisit:** 06-01 ex3, ex4; 06-02 ex3, ex4.
- **Files:** parser from S2, `src/response.cpp`, `src/connection.cpp`, `tests/test_connection.cpp`.
- **Run:** `ctest --test-dir 06-side/build -L '^S3$' --no-tests=error --output-on-failure`
- **Done when:** two pipelined requests get two responses in order; `Connection: close` closes;
  an oversized body gets 413 without being stored; short reads and writes change nothing.
- **Watch out:** after an error that leaves request bytes unread or the framing unknown (413,
  431, 400), send `Connection: close` and close. Otherwise the leftovers are parsed as the next
  request. Closing with unread input can reset the connection before the client sees your
  reply; RFC 9112 §9.6 describes how to close gently.

## S4. Static files (R3)
- **Goal:** serve a configured root with the right type and length; refuse escapes.
- **Revisit:** 06-03 ex1, ex2 and its notes; 02-tools 03.
- **Files:** `src/files.cpp`, `tests/test_files.cpp` (make the test tree in a temporary folder).
- **Run:** `ctest --test-dir 06-side/build -L '^S4$' --no-tests=error --output-on-failure`
- **Done when:** 200, 404 and 405 behave; `..`, `%2e%2e`, paths that are still absolute after
  you map the target into the root (such as `//etc/passwd`) and symlinks out of the root are
  refused; no error body contains a filesystem path.
- **Note:** every normal target starts with `/` (`/notes/a.txt`) and means "relative to the
  root". Unlike the lesson's flat box, nested folders are legal here, so `is_plain_name`'s
  no-`/` rule cannot be applied to the whole path. Still reject a decoded NUL byte (`%00`):
  `canonical` and `open` silently stop reading the name there.

## S5. `/health` and configuration (R3, R5)
- **Goal:** a JSON health endpoint and a strictly parsed config with safe defaults.
- **Revisit:** 02-tools 04 and the JSON parser you wrote for `benchlab`; 02-tools 03.
- **Files:** `src/config.cpp`, `src/routes.cpp`, `tests/test_config.cpp`, `tests/test_routes.cpp`.
- **Run:** `ctest --test-dir 06-side/build -L '^S5$' --no-tests=error --output-on-failure`
- **Done when:** `/health` returns valid JSON with the right headers; unknown keys and bad
  values are rejected with a message; without a config it binds to loopback only.

## S6. Many clients (R1, R4)
- **Goal:** bounded thread-per-connection or your `workpool`, idle timeouts, shutdown that
  joins everything. An internal error gives 500, not a dead server.
- **Watch out:** the stop request must wake every place that waits: the accept loop (listener
  and stop descriptor in one `poll`), each connection's read, and each `send`, which blocks
  when the client stops reading. An idle timeout alone never fires for a client that sends a
  byte now and then: give each whole request and response a deadline too.
- **Revisit:** 04-concurrency 01, 02, 03, 05; 06-03 ex3, ex5.
- **Files:** `src/server.cpp`, `tests/test_concurrency.cpp`.
- **Run:** `ctest --test-dir 06-side/build -L '^S6$' --no-tests=error --output-on-failure`, then
  under TSan:
  ```sh
  cmake -S 06-side -B 06-side/build/tsan -G Ninja -DCMAKE_BUILD_TYPE=Debug \
        -DCMAKE_CXX_FLAGS=-fsanitize=thread -DCMAKE_EXE_LINKER_FLAGS=-fsanitize=thread
  cmake --build 06-side/build/tsan
  ctest --test-dir 06-side/build/tsan -L '^S6$' --no-tests=error --output-on-failure
  ```
- **Done when:** slow and silent clients time out; the connection limit holds; stopping under
  load returns; TSan is clean.

## S7. Fuzzing and hostile input (R6, R7)
- **Goal:** a libFuzzer target for the request parser, a corpus, raw-socket and `curl` tests.
- **Revisit:** 02-tools 02.
- **Files:** `tests/fuzz_request.cpp`, `tests/corpus/`, `tests/curl_tests.sh`. The `S7` test
  replays the corpus; the long fuzzing run is a separate manual command you put in your README.
  libFuzzer needs clang++, so build the fuzz target only when the compiler is Clang and let
  the g++ build replay the corpus through a small test of your own.
- **Run:** `ctest --test-dir 06-side/build -L '^S7$' --no-tests=error --output-on-failure`
- **Done when:** a sustained fuzzing run with sanitizers is clean; every past crash has a
  corpus entry; the whole test set passes under ASan/UBSan.

## S8. Benchmark, README, CI (R8)
- **Goal:** reproducible requests/s and p50/p99 over keep-alive connections.
- **Revisit:** 02-tools 06; 03-machine 02.
- **Files:** `benchmarks/`, the module `README.md`, your CI workflow. The `S8` test is a short
  smoke run of the load client with no speed threshold.
- **Run:** `ctest --test-dir 06-side/build -L '^S8$' --no-tests=error --output-on-failure`;
  measure with a separate build using `-DCMAKE_BUILD_TYPE=Release`.
- **Done when:** the README states subset, limits, config, security notes, client tool,
  concurrency, hardware and results; CI is green.
