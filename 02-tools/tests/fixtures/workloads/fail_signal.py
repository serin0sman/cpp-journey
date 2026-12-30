#!/usr/bin/env python3
"""Write a marker to stderr, then terminate the process with SIGKILL."""

import os
import signal
import sys

sys.stderr.write("stderr-killed-by-signal\n")
sys.stderr.flush()
os.kill(os.getpid(), signal.SIGKILL)
