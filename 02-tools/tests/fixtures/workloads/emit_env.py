#!/usr/bin/env python3
"""Print BENCHLAB_EMIT from the environment, or fail if it is unset."""

import os
import sys

value = os.environ.get("BENCHLAB_EMIT")
if value is None:
    sys.stderr.write("BENCHLAB_EMIT is not set\n")
    sys.stderr.flush()
    sys.exit(5)
sys.stdout.write(value + "\n")
