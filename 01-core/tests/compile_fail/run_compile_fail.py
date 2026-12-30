#!/usr/bin/env python3
"""Compile-fail acceptance runner for the `quantity` capstone.

Each case is a small translation unit that MUST be rejected by the compiler.
For every case this script checks two things:

  1. the compiler exits non-zero (the translation unit must not compile);
  2. the combined diagnostic contains the substrings listed in cases.json
     (`expect_all`), and at least one of the `expect_any` substrings. Those
     patterns are the message-quality part of requirement R3: a rejection must
     be explained in terms of the units/dimensions involved, not just a deep
     template trace.

The script uses only the Python standard library and invokes the compiler
directly (no CMake build of the cases), so a case may fail for the right
reason even while the rest of the project is still full of TODO stubs.

Usage (normally invoked by CTest, one case at a time):

    python3 tests/compile_fail/run_compile_fail.py \
        --cxx g++ --include include --case add_length_and_time

Run every case at once by omitting --case. Add `--verbose` to print the full
compiler diagnostic for passing cases too.

To add a case: drop a new `*.cpp` next to this file, add an entry to
`cases.json`, re-run `cmake --preset debug` (CMake globs the sources) and then
`ctest --preset debug`.

Exit code: 0 if every selected case passes, 1 if any case fails, 2 on usage or
manifest errors.
"""

from __future__ import annotations

import argparse
import json
import os
import subprocess
import sys
from pathlib import Path


def compiler_is_clang(cxx: str) -> bool:
    return "clang" in Path(cxx).name.lower()


def manifest_error(message: str) -> None:
    """Report a manifest/usage problem and exit with status 2."""
    print(f"error: {message}", file=sys.stderr)
    raise SystemExit(2)


def load_cases(cases_dir: Path) -> list[dict]:
    manifest_path = cases_dir / "cases.json"
    try:
        data = json.loads(manifest_path.read_text(encoding="utf-8"))
    except OSError as error:
        manifest_error(f"cannot read {manifest_path}: {error}")
    except json.JSONDecodeError as error:
        manifest_error(f"{manifest_path} is not valid JSON: {error}")
    cases = data.get("cases", []) if isinstance(data, dict) else data
    if not isinstance(cases, list) or not cases:
        manifest_error(f"{manifest_path} contains no cases")
    for case in cases:
        if not isinstance(case, dict) or "name" not in case or "source" not in case:
            manifest_error(f"each case needs 'name' and 'source' in {manifest_path}")
    return cases


def run_case(case: dict, args: argparse.Namespace, cases_dir: Path) -> bool:
    name = case["name"]
    source = cases_dir / case["source"]
    if not source.is_file():
        print(f"FAIL compile_fail.{name}: source file not found: {source}")
        return False

    command = [
        args.cxx,
        f"-std={args.std}",
        "-fsyntax-only",
        # Colour codes would break substring matching; ask the compiler to
        # emit plain text (the wording stays English via LC_ALL below).
        "-fno-color-diagnostics" if compiler_is_clang(args.cxx) else "-fno-diagnostics-color",
        "-I",
        str(args.include),
        str(source),
    ]
    environment = dict(os.environ)
    environment["LC_ALL"] = "C"
    environment["LANG"] = "C"
    environment.pop("GCC_COLORS", None)

    try:
        result = subprocess.run(
            command,
            capture_output=True,
            text=True,
            env=environment,
            timeout=args.timeout,
            check=False,
        )
    except FileNotFoundError:
        print(f"FAIL compile_fail.{name}: compiler not found: {args.cxx}")
        return False
    except subprocess.TimeoutExpired:
        print(f"FAIL compile_fail.{name}: compiler timed out after {args.timeout}s")
        return False

    diagnostic = (result.stdout or "") + (result.stderr or "")
    expect_all = case.get("expect_all", [])
    expect_any = case.get("expect_any", [])

    if result.returncode == 0:
        print(
            f"FAIL compile_fail.{name}: the translation unit COMPILED, but it must be rejected.\n"
            f"  source: {source}\n"
            f"  TODO: implement the constraint/static_assert that rejects this operation "
            f"(see the TODO comments in include/quantity/ and {cases_dir / 'cases.json'})."
        )
        return False

    missing = [pattern for pattern in expect_all if pattern not in diagnostic]
    if expect_any and not any(pattern in diagnostic for pattern in expect_any):
        missing.append("any of " + repr(expect_any))
    if missing:
        print(
            f"FAIL compile_fail.{name}: rejected (good), but the diagnostic is missing the "
            f"expected wording {missing}.\n"
            f"  source: {source}\n"
            f"  Make the error message name the units/dimensions involved. "
            f"Expected patterns are in {cases_dir / 'cases.json'}."
        )
        print_diagnostic(diagnostic, verbose=True)
        return False

    print(f"PASS compile_fail.{name}: rejected with the expected diagnostic")
    if args.verbose:
        print_diagnostic(diagnostic, verbose=True)
    return True


def print_diagnostic(diagnostic: str, *, verbose: bool) -> None:
    lines = [line for line in diagnostic.splitlines() if line.strip()]
    if not lines:
        return
    limit = 60 if verbose else 10
    if len(lines) > limit:
        lines = lines[:limit] + [f"... ({len(lines) - limit} more lines)"]
    print("  --- compiler diagnostic ---")
    for line in lines:
        print(f"  {line}")
    print("  --- end diagnostic ---")


def parse_args(argv: list[str]) -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--cxx", required=True, help="C++ compiler (g++ or clang++)")
    parser.add_argument("--include", required=True, type=Path, help="path to the include/ directory")
    parser.add_argument(
        "--cases-dir",
        type=Path,
        default=Path(__file__).resolve().parent,
        help="directory containing cases.json and the .cpp files (default: this script's directory)",
    )
    parser.add_argument(
        "--case",
        action="append",
        default=None,
        metavar="NAME",
        help="run only this case (repeatable); default: every case in cases.json",
    )
    parser.add_argument("--std", default="c++20", help="C++ standard passed to the compiler")
    parser.add_argument("--timeout", type=float, default=60.0, help="per-compiler timeout in seconds")
    parser.add_argument("--verbose", action="store_true", help="print diagnostics for passing cases too")
    return parser.parse_args(argv)


def main(argv: list[str]) -> int:
    args = parse_args(argv)
    args.include = args.include.resolve()
    cases_dir = args.cases_dir.resolve()

    cases = load_cases(cases_dir)
    by_name = {case["name"]: case for case in cases}
    if args.case:
        unknown = [name for name in args.case if name not in by_name]
        if unknown:
            print(
                f"error: case(s) not listed in {cases_dir / 'cases.json'}: "
                f"{', '.join(unknown)}. Add an entry with 'name', 'source' and your "
                f"expect_* patterns (known cases: {', '.join(by_name)}).",
                file=sys.stderr,
            )
            return 2
        selected = [by_name[name] for name in args.case]
    else:
        selected = list(cases)

    passed = 0
    for case in selected:
        if run_case(case, args, cases_dir):
            passed += 1

    failed = len(selected) - passed
    print(
        f"compile-fail summary: {passed}/{len(selected)} passed"
        + (f", {failed} failed" if failed else "")
    )
    return 0 if failed == 0 else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
