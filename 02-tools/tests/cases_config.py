"""Config validation tests: strict parsing, location-bearing errors (SPEC sections 3-4)."""

from __future__ import annotations

from harness import (
    expect_exit,
    expect_location,
    expect_stdout_empty,
    check,
    check_contains,
    test,
)


def _check_invalid_config(ctx, config_path, *, line=None, line_set=None, tokens=(),
                          tokens_ci=(), what=None):
    what = what or f"invalid config {config_path.name}"
    report_path = ctx.tmp_path("should_not_exist_report.json")
    if report_path.exists():
        report_path.unlink()
    result = ctx.run(["run", "--config", str(config_path), "--report-json", str(report_path)])
    expect_exit(result, 2, what)
    expect_stdout_empty(result, what)
    location = expect_location(result, config_path, line=line, line_set=line_set,
                               tokens=tokens, tokens_ci=tokens_ci, what=what)
    check(not report_path.exists(), f"{what}: no report may be written for a config error")
    return location


@test("config.missing_file")
def config_missing_file(ctx):
    missing = ctx.tmp_path("no-such-config-xyz.json")
    report_path = ctx.tmp_path("missing_config_report.json")
    result = ctx.run(["run", "--config", str(missing), "--report-json", str(report_path)])
    expect_exit(result, 2, "missing config file")
    expect_stdout_empty(result, "missing config file")
    check_contains(result.stderr, "benchlab: error:", "missing config file diagnostic")
    check_contains(result.stderr, str(missing), "missing config file diagnostic should name the path")
    check(not report_path.exists(), "missing config file: no report may be written")


@test("config.invalid_json_syntax")
def config_invalid_json_syntax(ctx):
    bad = ctx.bad_config("invalid_json.json")
    _check_invalid_config(ctx, bad, line=8, tokens_ci=("invalid json",),
                          what="config with invalid JSON syntax")


@test("config.empty_file")
def config_empty_file(ctx):
    bad = ctx.bad_config("empty.json")
    _check_invalid_config(ctx, bad, line=1, tokens_ci=("invalid json",),
                          what="empty config file")


@test("config.binary_garbage")
def config_binary_garbage(ctx):
    bad = ctx.bad_config("binary_garbage.bin")
    _check_invalid_config(ctx, bad, line=1, tokens_ci=("invalid json",),
                          what="config file containing binary garbage")


@test("config.reject_unknown_fields")
def config_reject_unknown_fields(ctx):
    cases = [
        ("unknown_top_level.json", 7, ("mystery_option",)),
        ("unknown_case_field.json", 12, ("turbo",)),
        ("decision_unknown_field.json", 3, ("beta",)),
        ("wall_time_with_unit.json", 9, ("unit",)),
    ]
    for name, line, tokens in cases:
        _check_invalid_config(ctx, ctx.bad_config(name), line=line, tokens=tokens,
                              what=f"unknown field rejection ({name})")


@test("config.reject_missing_fields")
def config_reject_missing_fields(ctx):
    cases = [
        ("missing_required.json", ("repetitions",)),
        ("stdout_missing_unit.json", ("unit",)),
        ("subprocess_missing_command.json", ("command",)),
        ("subprocess_missing_timeout.json", ("timeout_ms",)),
        ("bad_metric_missing_source.json", ("source",)),
    ]
    for name, tokens in cases:
        _check_invalid_config(ctx, ctx.bad_config(name), tokens=tokens,
                              what=f"missing required field rejection ({name})")


@test("config.reject_wrong_types_and_ranges")
def config_reject_wrong_types_and_ranges(ctx):
    cases = [
        ("wrong_type.json", 8, ("repetitions",)),
        ("bad_command_type.json", 10, ("command",)),
        ("bad_env.json", 11, ("PATH",)),
        ("bad_metric_source.json", 9, ("source",)),
        ("bad_metric_unit.json", 9, ("unit",)),
        ("bad_seed.json", 3, ("seed",)),
        ("bad_min_effect.json", 3, ("min_effect",)),
        ("bad_alpha.json", 3, ("alpha",)),
        ("repetitions_zero.json", 8, ("repetitions",)),
        ("warmup_negative.json", 7, ("warmup",)),
        ("timeout_zero.json", 11, ("timeout_ms",)),
    ]
    for name, line, tokens in cases:
        _check_invalid_config(ctx, ctx.bad_config(name), line=line, tokens=tokens,
                              what=f"wrong type/range rejection ({name})")


@test("config.reject_bad_values")
def config_reject_bad_values(ctx):
    cases = [
        ("bad_mode.json", 6, None, ("mode",)),
        ("bad_cwd.json", 11, None, ("cwd",)),
        ("unsupported_version.json", 2, None, ("schema_version",)),
        ("empty_cases.json", 3, None, ("cases",)),
        ("duplicate_names.json", None, {4, 6}, ("dup_case",)),
        ("inprocess_with_command.json", 11, None, ("command",)),
        ("inprocess_stdout_metric.json", None, None, ("stdout",)),
    ]
    for name, line, line_set, tokens in cases:
        _check_invalid_config(ctx, ctx.bad_config(name), line=line, line_set=line_set,
                              tokens=tokens, what=f"bad value rejection ({name})")


@test("config.error_writes_no_report")
def config_error_writes_no_report(ctx):
    bad = ctx.bad_config("invalid_json.json")
    report_json = ctx.tmp_path("sentinel_report.json")
    report_md = ctx.tmp_path("sentinel_report.md")
    sentinel = "sentinel: must not be overwritten\n"
    report_json.write_text(sentinel, encoding="utf-8")
    report_md.write_text(sentinel, encoding="utf-8")
    result = ctx.run([
        "run", "--config", str(bad),
        "--report-json", str(report_json), "--report-md", str(report_md),
    ])
    expect_exit(result, 2, "config error with report paths")
    expect_stdout_empty(result, "config error with report paths")
    expect_location(result, bad, line=8, tokens_ci=("invalid json",),
                    what="config error with report paths")
    check(report_json.read_text(encoding="utf-8") == sentinel,
          "a config error must not overwrite an existing --report-json file")
    check(report_md.read_text(encoding="utf-8") == sentinel,
          "a config error must not overwrite an existing --report-md file")


@test("inprocess.unknown_callable")
def inprocess_unknown_callable(ctx):
    cfg = ctx.config("inprocess_unknown.json")
    _check_invalid_config(ctx, cfg, line=7, tokens=("definitely_not_registered",),
                          what="unknown in-process callable")
