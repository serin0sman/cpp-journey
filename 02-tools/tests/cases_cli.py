"""CLI contract tests: help, version, usage errors (docs/SPEC.md sections 2-3)."""

from __future__ import annotations

from harness import (
    VERSION_LINE_RE,
    SEMVER_RE,
    check,
    check_contains,
    check_eq,
    expect_exit,
    expect_stdout_empty,
    expect_stderr_empty,
    test,
)

CONFIG = "tests/fixtures/configs/run_basic.json"
COMPARE_CONFIG = "tests/fixtures/configs/compare_regression.json"
BASELINE = "tests/fixtures/baselines/baseline_1ms.json"


def _usage_error(ctx, args, *, must_contain, what):
    result = ctx.run(args)
    expect_exit(result, 2, what)
    expect_stdout_empty(result, what)
    for token in must_contain:
        check_contains(result.stderr, token, f"{what}: stderr should name the offending input")
    return result


@test("cli.no_args")
def cli_no_args(ctx):
    result = ctx.run([])
    expect_exit(result, 2, "benchlab with no arguments")
    expect_stdout_empty(result, "benchlab with no arguments")
    check_contains(result.stderr.casefold(), "usage", "no-args diagnostic", casefold=True)
    check_contains(result.stderr.casefold(), "benchlab", "no-args diagnostic", casefold=True)


@test("cli.help")
def cli_help(ctx):
    for args in (["--help"], ["-h"], ["help"]):
        what = f"benchlab {' '.join(args)}"
        result = ctx.run(args)
        expect_exit(result, 0, what)
        expect_stderr_empty(result, what)
        out = result.stdout
        check_contains(out.casefold(), "benchlab", f"{what}: help text", casefold=True)
        for command in ("run", "record", "compare", "help"):
            check_contains(out, command, f"{what}: help text should list the {command} command")
        for option in ("--config", "--baseline", "--report-json", "--report-md",
                       "--min-effect", "--alpha", "--seed"):
            check_contains(out, option, f"{what}: general help should mention {option}")


@test("cli.command_help")
def cli_command_help(ctx):
    required = {
        "run": ("--config", "--report-json", "--report-md", "--seed"),
        "record": ("--config", "--baseline", "--report-json", "--report-md", "--seed"),
        "compare": ("--config", "--baseline", "--report-json", "--report-md",
                    "--min-effect", "--alpha", "--seed"),
    }
    for command, options in required.items():
        for args in ([command, "--help"], ["help", command]):
            what = f"benchlab {' '.join(args)}"
            result = ctx.run(args)
            expect_exit(result, 0, what)
            expect_stderr_empty(result, what)
            for option in options:
                check_contains(result.stdout, option, f"{what}: command help should list {option}")


@test("cli.version")
def cli_version(ctx):
    result = ctx.run(["--version"])
    expect_exit(result, 0, "benchlab --version")
    expect_stderr_empty(result, "benchlab --version")
    lines = [line for line in result.stdout.splitlines() if line.strip()]
    check_eq(len(lines), 1, "benchlab --version should print exactly one line")
    match = VERSION_LINE_RE.match(lines[0].strip())
    check(match is not None, f"benchlab --version: expected 'benchlab <version>', got {lines[0]!r}")
    check(SEMVER_RE.match(match.group(1)) is not None,
          f"benchlab --version: version should look like MAJOR.MINOR.PATCH, got {match.group(1)!r}")


@test("cli.unknown_command")
def cli_unknown_command(ctx):
    _usage_error(ctx, ["frobnicate"], must_contain=["frobnicate"], what="unknown command")


@test("cli.unknown_option")
def cli_unknown_option(ctx):
    _usage_error(ctx, ["run", "--config", CONFIG, "--bogus", "1"],
                 must_contain=["--bogus"], what="unknown option")
    _usage_error(ctx, ["run", "--bogus"], must_contain=["--bogus"], what="unknown option without value")


@test("cli.missing_required_option")
def cli_missing_required_option(ctx):
    cases = [
        (["run"], "--config", "run without --config"),
        (["record", "--baseline", BASELINE], "--config", "record without --config"),
        (["compare", "--baseline", BASELINE], "--config", "compare without --config"),
        (["compare", "--config", COMPARE_CONFIG], "--baseline", "compare without --baseline"),
        (["record", "--config", CONFIG], "--baseline", "record without --baseline"),
    ]
    for args, option, what in cases:
        _usage_error(ctx, args, must_contain=[option], what=what)


@test("cli.missing_option_value")
def cli_missing_option_value(ctx):
    cases = [
        (["run", "--config"], "--config", "run --config without a value"),
        (["compare", "--config", COMPARE_CONFIG, "--baseline"], "--baseline",
         "compare --baseline without a value"),
        (["run", "--config", CONFIG, "--report-json"], "--report-json",
         "run --report-json without a value"),
        (["run", "--config", CONFIG, "--seed"], "--seed", "run --seed without a value"),
    ]
    for args, option, what in cases:
        _usage_error(ctx, args, must_contain=[option], what=what)


@test("cli.invalid_option_values")
def cli_invalid_option_values(ctx):
    bad_values = [
        ("--alpha", "0"),
        ("--alpha", "1"),
        ("--alpha", "abc"),
        ("--min-effect", "-1"),
        ("--min-effect", "nan"),
        ("--min-effect", "inf"),
        ("--seed", "abc"),
        ("--seed", "-3"),
        ("--seed", "1.5"),
    ]
    for option, value in bad_values:
        what = f"compare with {option} {value}"
        report = ctx.tmp_path("invalid_value_report.json")
        result = ctx.run([
            "compare", "--config", COMPARE_CONFIG, "--baseline", BASELINE,
            option, value, "--report-json", str(report),
        ])
        expect_exit(result, 2, what)
        expect_stdout_empty(result, what)
        check_contains(result.stderr, option, f"{what}: stderr should name {option}")
        check(not report.exists(), f"{what}: no report should be written for a usage error")
        if report.exists():
            report.unlink()


@test("cli.duplicate_option")
def cli_duplicate_option(ctx):
    cases = [
        (["run", "--config", CONFIG, "--config", CONFIG], "--config",
         "duplicate --config"),
        (["run", "--config", CONFIG, "--report-json", "a.json", "--report-json", "b.json"],
         "--report-json", "duplicate --report-json"),
        (["compare", "--config", COMPARE_CONFIG, "--baseline", BASELINE, "--seed", "1", "--seed", "2"],
         "--seed", "duplicate --seed"),
    ]
    for args, option, what in cases:
        _usage_error(ctx, args, must_contain=[option], what=what)


@test("cli.inapplicable_option")
def cli_inapplicable_option(ctx):
    cases = [
        (["run", "--config", CONFIG, "--baseline", BASELINE], "--baseline",
         "run with --baseline"),
        (["run", "--config", CONFIG, "--alpha", "0.05"], "--alpha", "run with --alpha"),
        (["run", "--config", CONFIG, "--min-effect", "0.1"], "--min-effect", "run with --min-effect"),
        (["record", "--config", CONFIG, "--baseline", BASELINE, "--min-effect", "0.1"],
         "--min-effect", "record with --min-effect"),
        (["record", "--config", CONFIG, "--baseline", BASELINE, "--alpha", "0.05"],
         "--alpha", "record with --alpha"),
    ]
    for args, option, what in cases:
        _usage_error(ctx, args, must_contain=[option], what=what)


@test("cli.positional_argument")
def cli_positional_argument(ctx):
    _usage_error(ctx, ["run", CONFIG], must_contain=[CONFIG],
                 what="positional argument after run")
    _usage_error(ctx, ["compare", "--config", COMPARE_CONFIG, "--baseline", BASELINE, "extra"],
                 must_contain=["extra"], what="positional argument after compare options")
