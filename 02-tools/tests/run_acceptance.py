#!/usr/bin/env python3
"""Runner for the benchlab Level 2 acceptance suite.

Usage:
    python3 tests/run_acceptance.py --list
    python3 tests/run_acceptance.py --benchlab build/debug/benchlab [TEST_ID ...]
    python3 tests/run_acceptance.py --benchlab build/debug/benchlab          # run all

CTest invokes this once per test id (see CMakeLists.txt), passing
--benchlab "$<TARGET_FILE:benchlab>". You can also run it by hand without
CTest; with no --benchlab it looks at $BENCHLAB, then build/debug/benchlab.

Exit status: 0 if all selected tests pass, 1 if any fails, 2 for a usage or
environment error (e.g. the benchlab binary has not been built).
"""

from __future__ import annotations

import argparse
import os
import sys
import tempfile
import time
import traceback
from pathlib import Path

HERE = Path(__file__).resolve().parent
MODULE_ROOT = HERE.parent
if str(HERE) not in sys.path:
    sys.path.insert(0, str(HERE))

import harness  # noqa: E402

# Importing these modules registers their tests in harness.TESTS.
import cases_cli  # noqa: E402,F401
import cases_config  # noqa: E402,F401
import cases_run  # noqa: E402,F401
import cases_compare  # noqa: E402,F401


def _resolve_benchlab(cli_value: str | None) -> Path:
    candidate = cli_value or os.environ.get("BENCHLAB")
    if candidate:
        return Path(candidate).expanduser().resolve()
    return (MODULE_ROOT / "build" / "debug" / "benchlab").resolve()


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Run the benchlab Level 2 black-box acceptance suite.",
        epilog="Tests live in cases_*.py; the contract is docs/SPEC.md.",
    )
    parser.add_argument("--benchlab", help="path to the benchlab executable "
                        "(default: $BENCHLAB or build/debug/benchlab)")
    parser.add_argument("--list", action="store_true", help="list test ids and exit")
    parser.add_argument("tests", nargs="*", help="test ids to run (default: all)")
    args = parser.parse_args(argv)

    all_ids = list(harness.TESTS)
    if args.list:
        for test_id in all_ids:
            print(test_id)
        return 0

    benchlab = _resolve_benchlab(args.benchlab)
    if not benchlab.is_file():
        print(
            f"run_acceptance.py: benchlab executable not found at {benchlab}\n"
            f"  build it first: cmake --preset debug && cmake --build --preset debug\n"
            f"  or pass --benchlab /path/to/benchlab (or set $BENCHLAB)",
            file=sys.stderr,
        )
        return 2

    selected = args.tests or all_ids
    unknown = [test_id for test_id in selected if test_id not in harness.TESTS]
    if unknown:
        print(f"run_acceptance.py: unknown test id(s): {', '.join(unknown)}", file=sys.stderr)
        print("run with --list to see the available ids", file=sys.stderr)
        return 2
    # Preserve registry order, and run each requested id once.
    selected = [test_id for test_id in all_ids if test_id in set(selected)]

    started = time.monotonic()
    passed: list[str] = []
    failed: list[tuple[str, str]] = []
    for test_id in selected:
        func = harness.TESTS[test_id]
        with tempfile.TemporaryDirectory(prefix="benchlab-acc-") as tmp:
            ctx = harness.Ctx(benchlab, MODULE_ROOT, Path(tmp))
            try:
                func(ctx)
            except harness.Failure as exc:
                failed.append((test_id, str(exc)))
                print(f"FAIL {test_id}: {exc}")
            except Exception:  # noqa: BLE001 - harness bug or unexpected crash; report it as a test failure
                detail = traceback.format_exc()
                failed.append((test_id, f"unexpected error in test/harness:\n{detail}"))
                print(f"FAIL {test_id}: unexpected error in test/harness:\n{detail}")
            else:
                passed.append(test_id)
                print(f"PASS {test_id}")

    elapsed = time.monotonic() - started
    print(f"\n{len(passed)} passed, {len(failed)} failed, {len(selected)} selected "
          f"({elapsed:.1f}s)")
    if failed:
        print("failed: " + ", ".join(test_id for test_id, _ in failed))
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
