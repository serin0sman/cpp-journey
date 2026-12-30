#!/usr/bin/env python3
"""Sleep for the given number of seconds and exit 0."""

import sys
import time

seconds = float(sys.argv[1]) if len(sys.argv) > 1 else 0.05
time.sleep(seconds)
