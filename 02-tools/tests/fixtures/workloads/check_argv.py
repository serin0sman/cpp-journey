#!/usr/bin/env python3
"""Verify that benchlab passes command arguments verbatim (no shell).

Expects exactly: ["hello world", "a;b", "$HOME", "--flag=1"]. On success it
prints 42000 (ns) for a stdout-metric config; on mismatch it writes a
diagnostic to stderr and exits 9.
"""

import sys

expected = ["hello world", "a;b", "$HOME", "--flag=1"]
got = sys.argv[1:]
if got != expected:
    sys.stderr.write(f"argv mismatch: got {got!r}, expected {expected!r}\n")
    sys.stderr.flush()
    sys.exit(9)
sys.stdout.write("42000\n")
