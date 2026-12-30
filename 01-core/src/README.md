# src/

The compiled part of the library (`quantity_io`, the IO+parse target).

| File | State | What it is |
|---|---|---|
| `parse.cpp` | **TODO** | `quantity::detail::parse_text`: the scanner/parser for `parse_quantity`. The grammar and error contract live in `include/quantity/parse.hpp`; the tests are in `tests/test_parse.cpp`. |
| `io.cpp` | provided | `quantity::detail::unit_expression`: the canonical base-unit formatter shared by `to_string` and parser diagnostics. |

`to_string` itself is a small template in `include/quantity/io.hpp` (TODO). You may
move it here or split the parser into more `.cpp` files if that helps; keep the
targets layered (`quantity_dimensions` → `quantity_units` → `quantity_io` → `quantity`)
and the public headers in `include/quantity/` stable.
