#!/usr/bin/env python3
"""Print the argument verbatim as the only stdout line.

Used by configs whose metric source is "stdout": the child's stdout must be
exactly one decimal number (plus whitespace). Passing "not-a-number", "-5" or
"nan" exercises the invalid-output path.
"""

import sys

value = sys.argv[1] if len(sys.argv) > 1 else "1000000"
sys.stdout.write(value + "\n")
