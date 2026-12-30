#!/usr/bin/env python3
"""Print `base + (pid % jitter)`, a deterministic bounded band in ns.

The PID-dependent jitter gives the samples a small non-zero spread without
depending on wall-clock time, so comparison decisions are reproducible:
  * baseline band around 1,000,000 ns  vs candidate band around 20,000,000 ns
    -> clearly a regression;
  * two bands around 1,000,000 ns      -> clearly no meaningful change;
  * baseline around 20,000,000 ns      vs candidate around 1,000,000 ns
    -> clearly an improvement.
"""

import os
import sys

base = int(sys.argv[1]) if len(sys.argv) > 1 else 1000000
jitter = os.getpid() % 5000
sys.stdout.write(f"{base + jitter}\n")
