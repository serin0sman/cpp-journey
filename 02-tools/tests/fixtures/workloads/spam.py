#!/usr/bin/env python3
"""Write a large amount to stdout and stderr, then exit 0.

Both streams exceed a typical pipe buffer, so a runner that waits for the
child before draining the pipes deadlocks (and hits its timeout). A runner
that drains stdout and stderr concurrently completes normally.
"""

import sys

count = int(sys.argv[1]) if len(sys.argv) > 1 else 131072
sys.stdout.write("o" * count + "\n")
sys.stdout.flush()
sys.stderr.write("e" * count + "\n")
sys.stderr.flush()
