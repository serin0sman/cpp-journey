#!/usr/bin/env python3
"""Packaging acceptance check for the `quantity` capstone.

Installs the current build into a scratch prefix and then configures and builds
`examples/` as a standalone CMake project that consumes the installed package
with `find_package(quantity CONFIG REQUIRED)`. This is the R7 acceptance check:
a consumer that knows nothing about this source tree must be able to link
`quantity::quantity`.

The example is built, not run: its runtime behaviour is part of the assignment
(the starter prints a TODO line until you finish it). Run it yourself with
`./build/debug/consumer/build/hubble` after CTest has run, or follow the README.

Only the Python standard library is used. Invoked by CTest as
`consumer_example_builds`.

Exit code: 0 if install + configure + build all succeed, 1 otherwise.
"""

from __future__ import annotations

import argparse
import shutil
import subprocess
import sys
from pathlib import Path


def run(command: list[str], *, cwd: Path | None = None) -> subprocess.CompletedProcess[str]:
    print("+ " + " ".join(str(part) for part in command), flush=True)
    return subprocess.run(
        [str(part) for part in command],
        cwd=str(cwd) if cwd else None,
        text=True,
        check=False,
    )


def parse_args(argv: list[str]) -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--cmake", required=True, help="path to the cmake executable")
    parser.add_argument("--build-dir", required=True, type=Path, help="the configured build directory")
    parser.add_argument("--source-dir", required=True, type=Path, help="the 01-core source directory")
    parser.add_argument("--generator", default="Ninja", help="CMake generator for the consumer project")
    parser.add_argument("--cxx", required=True, help="C++ compiler for the consumer project")
    parser.add_argument("--build-type", default="", help="build type to use for the consumer")
    parser.add_argument(
        "--sanitizer",
        default="none",
        choices=["none", "address", "thread"],
        help="sanitizer used by the parent build; the consumer must link the same runtime",
    )
    return parser.parse_args(argv)


def sanitizer_flags(sanitizer: str) -> list[str]:
    if sanitizer == "address":
        return ["-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                "-fno-omit-frame-pointer", "-g"]
    if sanitizer == "thread":
        return ["-fsanitize=thread", "-fno-omit-frame-pointer", "-g"]
    return []


def main(argv: list[str]) -> int:
    args = parse_args(argv)

    build_dir = args.build_dir.resolve()
    source_dir = args.source_dir.resolve()
    consumer_root = (build_dir / "consumer").resolve()
    # Defensive: only ever delete a scratch directory inside the build tree.
    if consumer_root.parent != build_dir:
        print(f"error: refusing to use consumer root outside the build dir: {consumer_root}", file=sys.stderr)
        return 1

    examples = source_dir / "examples"
    if not (examples / "CMakeLists.txt").is_file():
        print(f"error: examples/CMakeLists.txt not found under {source_dir}", file=sys.stderr)
        return 1

    if consumer_root.exists():
        shutil.rmtree(consumer_root)
    prefix = consumer_root / "prefix"
    consumer_build = consumer_root / "build"
    consumer_root.mkdir(parents=True)

    build_type = args.build_type or "Debug"

    # 1. Install the already-built project into the scratch prefix.
    install = run([args.cmake, "--install", str(build_dir), "--prefix", str(prefix)])
    if install.returncode != 0:
        print("FAIL: cmake --install failed", file=sys.stderr)
        return install.returncode

    # 2. Configure the standalone consumer against the installed package.
    configure = [
        args.cmake,
        "-S",
        str(examples),
        "-B",
        str(consumer_build),
        "-G",
        args.generator,
        f"-DCMAKE_PREFIX_PATH={prefix}",
        f"-DCMAKE_BUILD_TYPE={build_type}",
        f"-DCMAKE_CXX_COMPILER={args.cxx}",
    ]
    flags = sanitizer_flags(args.sanitizer)
    if flags:
        joined = " ".join(flags)
        configure += [f"-DCMAKE_CXX_FLAGS={joined}", f"-DCMAKE_EXE_LINKER_FLAGS={joined}"]
    configured = run(configure)
    if configured.returncode != 0:
        print("FAIL: configuring examples/ against the installed package failed", file=sys.stderr)
        return configured.returncode

    # 3. Build the example. Build-only: running it is the student's job.
    built = run([args.cmake, "--build", str(consumer_build)])
    if built.returncode != 0:
        print("FAIL: building the consumer example failed", file=sys.stderr)
        return built.returncode

    print("PASS: examples/hubble built against the installed quantity package")
    print(f"      installed prefix: {prefix}")
    print(f"      example binary:   {consumer_build / 'hubble'}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
