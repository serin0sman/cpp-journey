#!/usr/bin/env python3
"""Write a marker to stdout and stderr, then exit with the requested code."""

import sys

code = int(sys.argv[1]) if len(sys.argv) > 1 else 7
marker = sys.argv[2] if len(sys.argv) > 2 else "benchlab-child-failed"
sys.stdout.write("stdout-" + marker + "\n")
sys.stdout.flush()
sys.stderr.write("stderr-" + marker + "\n")
sys.stderr.flush()
sys.exit(code)
