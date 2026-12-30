#!/usr/bin/env python3
"""Record one invocation and print a stdout metric.

If BENCHLAB_COUNTER_FILE is set in the environment (inherited from benchlab or
set via the case's `env` object), append a line to it. Print the value of
BENCHLAB_EMIT (default "1000000") as the only stdout line.

The counter makes warmup/repetition counts observable: after a case with
warmup W and repetitions R succeeds, the file has W + R lines.
"""

import os
import sys

counter = os.environ.get("BENCHLAB_COUNTER_FILE")
if counter:
    with open(counter, "a", encoding="utf-8") as handle:
        handle.write("run\n")

value = os.environ.get("BENCHLAB_EMIT", "1000000")
sys.stdout.write(value + "\n")
