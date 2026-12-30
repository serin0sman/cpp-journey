"""Run-mode tests: sampling, metrics, metadata, failures and reports (SPEC sections 5, 8)."""

from __future__ import annotations

import math

from harness import (
    VERSION_LINE_RE,
    check,
    check_contains,
    check_eq,
    check_md_metadata,
    check_md_row,
    check_md_table,
    expect_exit,
    expect_stderr_empty,
    is_number,
    load_json_strict,
    md_first_line,
    md_sections,
    run_and_report,
    test,
    validate_report,
    write_json,
)


@test("run.exact_samples_stdout")
def run_exact_samples_stdout(ctx):
    cfg = ctx.config("run_basic.json")
    result, report, _, md_path = run_and_report(
        ctx, ["run", "--config", str(cfg)],
        report_name="run_basic.json", md_name="run_basic.md",
        expected_exit=0, what="run with stdout metric",
    )
    validate_report(report, "run")
    expect_stderr_empty(result, "run with stdout metric")
    check_contains(result.stdout, "metric_stdout", "run stdout summary should name the case")
    check_eq(report["metadata"]["config_path"], str(cfg), "metadata.config_path")
    check_eq(report["metadata"]["seed"], 12345, "metadata.seed default")
    check_eq(report["exit_code"], 0, "report.exit_code")

    case = report["cases"][0]
    check_eq(case["name"], "metric_stdout", "case.name")
    check_eq(case["mode"], "subprocess", "case.mode")
    check_eq(case["warmup"], 1, "case.warmup")
    check_eq(case["repetitions"], 4, "case.repetitions")
    check_eq(case["samples"], [1000000.0] * 4, "captured samples (ns)")
    summary = case["summary"]
    check_eq(summary["n"], 4, "summary.n")
    check_eq(summary["median"], 1000000.0, "summary.median for constant samples")
    check_eq(summary["mad"], 0.0, "summary.mad for constant samples")
    check_eq(summary["iqr"], 0.0, "summary.iqr for constant samples")
    check_eq(summary["min"], 1000000.0, "summary.min")
    check_eq(summary["max"], 1000000.0, "summary.max")
    check(summary["ci_low"] <= 1000000.0 <= summary["ci_high"],
          "bootstrap CI must contain the constant sample")

    md = md_path.read_text(encoding="utf-8")
    check_eq(md_first_line(md), "# benchlab run report", "markdown first line")
    sections = md_sections(md)
    check("## Run metadata" in sections, f"markdown missing '## Run metadata'; headings: {list(sections)}")
    check_md_metadata(sections["## Run metadata"], config_path=str(cfg), seed=12345)
    check("## Results" in sections, f"markdown missing '## Results'; headings: {list(sections)}")
    rows = check_md_table(
        sections["## Results"],
        ["case", "mode", "n", "median", "mad", "iqr", "ci low", "ci high", "status"],
        "run markdown results",
    )
    check_md_row(rows, "metric_stdout", ["ok"], "run markdown results")


@test("run.two_cases_order")
def run_two_cases_order(ctx):
    cfg = ctx.config("run_two_cases.json")
    result, report, _, _ = run_and_report(
        ctx, ["run", "--config", str(cfg)], report_name="run_two.json",
        expected_exit=0, what="run with two cases",
    )
    validate_report(report, "run")
    expect_stderr_empty(result, "run with two cases")
    check_eq([case["name"] for case in report["cases"]], ["case_first", "case_second"],
             "report case order must match config order")
    check_eq(report["cases"][0]["samples"], [1100.0, 1100.0], "case_first samples")
    check_eq(report["cases"][1]["samples"], [2200.0, 2200.0], "case_second samples")
    for name in ("case_first", "case_second"):
        check_contains(result.stdout, name, "stdout summary should name every case")


@test("run.units_conversion")
def run_units_conversion(ctx):
    workload = ctx.workload("emit_number.py")
    # The emitted values are chosen so every expected result is integral in ns,
    # so implementations that store samples as integer nanoseconds are fine.
    cases = [
        ("ns", "1250", 1250.0),
        ("us", "2.5", 2500.0),
        ("ms", "2.5", 2500000.0),
        ("s", "2.5", 2500000000.0),
    ]
    for unit, emitted, expected_ns in cases:
        what = f"stdout metric in {unit}"
        cfg_path = ctx.tmp_path(f"units_{unit}.json")
        write_json(cfg_path, {
            "schema_version": 1,
            "cases": [{
                "name": f"emit_{unit}",
                "mode": "subprocess",
                "warmup": 0,
                "repetitions": 3,
                "metric": {"source": "stdout", "unit": unit},
                "command": ["python3", str(workload), emitted],
                "timeout_ms": 5000,
            }],
        })
        result, report, _, _ = run_and_report(
            ctx, ["run", "--config", str(cfg_path)],
            report_name=f"units_{unit}_report.json", expected_exit=0, what=what,
        )
        validate_report(report, "run")
        expect_stderr_empty(result, what)
        check_eq(report["metadata"]["config_path"], str(cfg_path), f"{what}: metadata.config_path")
        samples = report["cases"][0]["samples"]
        check_eq(len(samples), 3, f"{what}: sample count")
        for i, sample in enumerate(samples):
            check(math.isclose(sample, expected_ns, rel_tol=1e-12, abs_tol=0.0),
                  f"{what}: sample[{i}] expected {expected_ns} ns, got {sample!r}")


@test("run.wall_time_positive")
def run_wall_time_positive(ctx):
    cfg = ctx.config("run_wall_time.json")
    result, report, _, _ = run_and_report(
        ctx, ["run", "--config", str(cfg)], report_name="run_wall_time.json",
        expected_exit=0, what="wall_time run",
    )
    validate_report(report, "run")
    expect_stderr_empty(result, "wall_time run")
    case = report["cases"][0]
    check_eq(case["name"], "sleepy", "case.name")
    check_eq(case["mode"], "subprocess", "case.mode")
    samples = case["samples"]
    check_eq(len(samples), 3, "wall_time sample count")
    for i, sample in enumerate(samples):
        check(is_number(sample) and sample > 0, f"wall_time sample[{i}] must be a positive number, got {sample!r}")
    check(case["summary"]["median"] > 0, "wall_time median must be positive")


@test("run.warmup_reps_env_inherited")
def run_warmup_reps_env_inherited(ctx):
    cfg = ctx.config("run_warmup_reps.json")
    counter = ctx.tmp_path("counter.txt")
    result, report, _, _ = run_and_report(
        ctx, ["run", "--config", str(cfg)], report_name="run_warmup_reps.json",
        expected_exit=0, env={"BENCHLAB_COUNTER_FILE": str(counter)},
        what="warmup/repetitions run",
    )
    validate_report(report, "run")
    expect_stderr_empty(result, "warmup/repetitions run")
    case = report["cases"][0]
    check_eq(case["warmup"], 2, "case.warmup")
    check_eq(case["repetitions"], 5, "case.repetitions")
    check_eq(case["samples"], [1000000.0] * 5, "samples should contain only the measured invocations")
    check(counter.is_file(),
          "the child must inherit benchlab's environment (counter file was not created)")
    invocations = counter.read_text(encoding="utf-8").splitlines()
    check_eq(len(invocations), 7, "invocations should be warmup + repetitions (2 + 5)")
    check_eq(case["summary"]["n"], 5, "summary.n must count measured samples only")


@test("run.env_overlay")
def run_env_overlay(ctx):
    cfg = ctx.config("run_env.json")
    result, report, _, _ = run_and_report(
        ctx, ["run", "--config", str(cfg)], report_name="run_env.json",
        expected_exit=0, env={"BENCHLAB_EMIT": "999"}, what="env overlay run",
    )
    validate_report(report, "run")
    expect_stderr_empty(result, "env overlay run")
    check_eq(report["cases"][0]["samples"], [12345.0, 12345.0],
             "config env must be overlaid on (and override) the inherited environment")


@test("run.argv_passthrough")
def run_argv_passthrough(ctx):
    cfg = ctx.config("run_argv.json")
    result, report, _, _ = run_and_report(
        ctx, ["run", "--config", str(cfg)], report_name="run_argv.json",
        expected_exit=0, what="argv passthrough run",
    )
    validate_report(report, "run")
    expect_stderr_empty(result, "argv passthrough run")
    check_eq(report["cases"][0]["samples"], [42000.0, 42000.0],
             "command arguments must be passed verbatim, without a shell (check_argv.py printed an error otherwise)")


@test("run.large_output_no_deadlock")
def run_large_output_no_deadlock(ctx):
    cfg = ctx.config("run_large_output.json")
    result, report, _, _ = run_and_report(
        ctx, ["run", "--config", str(cfg)], report_name="run_large_output.json",
        expected_exit=0, timeout=25.0, what="large output run",
    )
    validate_report(report, "run")
    expect_stderr_empty(result, "large output run")
    samples = report["cases"][0]["samples"]
    check_eq(len(samples), 1, "large output sample count")
    check(samples[0] > 0, "large output wall_time sample must be positive")


@test("run.relative_config_path")
def run_relative_config_path(ctx):
    cfg_rel = "tests/fixtures/configs/run_basic.json"
    report_path = ctx.tmp_path("relative_config_report.json")
    result = ctx.run(["run", "--config", cfg_rel, "--report-json", str(report_path)],
                     cwd=ctx.module_root)
    expect_exit(result, 0, "run with a relative config path from the module root")
    expect_stderr_empty(result, "run with a relative config path from the module root")
    report = load_json_strict(report_path)
    validate_report(report, "run")
    check_eq(report["metadata"]["config_path"], cfg_rel,
             "metadata.config_path must be the config path as given")
    check_eq(report["cases"][0]["samples"], [1000000.0] * 4,
             "relative config path: the config's relative cwd must resolve against the config's directory, "
             "not benchlab's working directory")
    check_contains(result.stdout, "metric_stdout", "stdout summary should name the case")


@test("run.metadata_seed_and_version")
def run_metadata_seed_and_version(ctx):
    version_result = ctx.run(["--version"])
    expect_exit(version_result, 0, "benchlab --version")
    match = VERSION_LINE_RE.match(version_result.stdout.strip())
    check(match is not None, f"benchlab --version output not in 'benchlab <version>' form: {version_result.stdout!r}")
    version = match.group(1)

    cfg = ctx.config("run_basic.json")
    result, report, _, _ = run_and_report(
        ctx, ["run", "--config", str(cfg)], report_name="meta_default.json",
        expected_exit=0, what="metadata run (default seed)",
    )
    validate_report(report, "run")
    expect_stderr_empty(result, "metadata run (default seed)")
    check_eq(report["tool_version"], version, "report.tool_version must equal --version")
    check_eq(report["metadata"]["benchlab_version"], version, "metadata.benchlab_version must equal --version")
    check_eq(report["metadata"]["seed"], 12345, "default seed")
    metadata = report["metadata"]
    check_eq(metadata["config_path"], str(cfg), "metadata.config_path")
    command_line = metadata["command_line"]
    check("run" in command_line, f"metadata.command_line should contain the subcommand, got {command_line!r}")
    check(str(cfg) in command_line, f"metadata.command_line should contain the config path, got {command_line!r}")
    check(len(metadata["build"]["type"]) > 0, "metadata.build.type must be non-empty")
    check(len(metadata["build"]["compiler"]) > 0, "metadata.build.compiler must be non-empty")
    check(len(metadata["host"]["os"]) > 0, "metadata.host.os must be non-empty")
    check(len(metadata["host"]["arch"]) > 0, "metadata.host.arch must be non-empty")
    check(metadata["host"]["cpu_count"] >= 1, "metadata.host.cpu_count must be >= 1")

    result_seed, report_seed, _, _ = run_and_report(
        ctx, ["run", "--config", str(cfg), "--seed", "777"], report_name="meta_seed.json",
        expected_exit=0, what="metadata run (--seed 777)",
    )
    validate_report(report_seed, "run")
    expect_stderr_empty(result_seed, "metadata run (--seed 777)")
    check_eq(report_seed["metadata"]["seed"], 777, "--seed must override the config/default seed")
    check_eq(report_seed["tool_version"], version, "report.tool_version on seeded run")


@test("run.stdout_summary_without_report_files")
def run_stdout_summary_without_report_files(ctx):
    cfg = ctx.config("run_basic.json")
    result = ctx.run(["run", "--config", str(cfg)])
    expect_exit(result, 0, "run without report flags")
    expect_stderr_empty(result, "run without report flags")
    check_contains(result.stdout, "metric_stdout", "stdout summary should name every case")
    check(result.stdout.strip() != "", "stdout summary should not be empty")


@test("run.failure_child_exit")
def run_failure_child_exit(ctx):
    cfg = ctx.config("run_child_exit.json")
    result, report, _, md_path = run_and_report(
        ctx, ["run", "--config", str(cfg)], report_name="run_child_exit.json",
        md_name="run_child_exit.md", expected_exit=3, what="child exit failure",
    )
    validate_report(report, "run")
    check_contains(result.stderr, "failing", "stderr should name the failed case")
    check_contains(result.stderr, "child_exit", "stderr should carry the error code")
    check_contains(result.stdout, "failing", "stdout summary should still name the failed case")

    case = report["cases"][0]
    check_eq(case["status"], "error", "case.status")
    error = case["error"]
    check_eq(error["code"], "child_exit", "error.code")
    check_contains(error["message"], "stderr-boom-from-child",
                   "child_exit message must include the child's stderr")
    check_contains(error["message"], "7", "child_exit message must include the child's exit status")
    check_eq(case["samples"], [], "failed case must not record samples")

    md = md_path.read_text(encoding="utf-8")
    check_eq(md_first_line(md), "# benchlab run report", "markdown first line")
    rows = check_md_table(
        md_sections(md)["## Results"],
        ["case", "mode", "n", "median", "mad", "iqr", "ci low", "ci high", "status"],
        "failed-case markdown results",
    )
    check_md_row(rows, "failing", ["error", "child_exit"], "failed-case markdown results")


@test("run.failure_child_signal")
def run_failure_child_signal(ctx):
    cfg = ctx.config("run_child_signal.json")
    result, report, _, _ = run_and_report(
        ctx, ["run", "--config", str(cfg)], report_name="run_child_signal.json",
        expected_exit=3, what="child signal failure",
    )
    validate_report(report, "run")
    check_contains(result.stderr, "killed", "stderr should name the failed case")
    check_contains(result.stderr, "child_signal", "stderr should carry the error code")
    check_contains(result.stdout, "killed", "stdout summary should still name the failed case")

    case = report["cases"][0]
    check_eq(case["status"], "error", "case.status")
    error = case["error"]
    check_eq(error["code"], "child_signal", "error.code")
    check_contains(error["message"], "stderr-killed-by-signal",
                   "child_signal message must include the child's stderr")
    check_contains(error["message"], "9", "child_signal message must include the signal number")
    check_eq(case["samples"], [], "failed case must not record samples")


@test("run.failure_timeout")
def run_failure_timeout(ctx):
    cfg = ctx.config("run_timeout.json")
    result, report, _, md_path = run_and_report(
        ctx, ["run", "--config", str(cfg)], report_name="run_timeout.json",
        md_name="run_timeout.md", expected_exit=3, timeout=20.0,
        what="timeout failure",
    )
    check(result.elapsed < 6.0,
          f"timeout not enforced promptly: benchlab took {result.elapsed:.2f}s for a 250 ms timeout "
          f"against a child that would sleep 10 s")
    validate_report(report, "run")
    check_contains(result.stderr, "slow", "stderr should name the failed case")
    check_contains(result.stderr, "timeout", "stderr should carry the error code")
    check_contains(result.stdout, "slow", "stdout summary should still name the failed case")

    case = report["cases"][0]
    check_eq(case["status"], "error", "case.status")
    error = case["error"]
    check_eq(error["code"], "timeout", "error.code")
    message = error["message"]
    check_contains(message, "250", "timeout message must include the timeout duration")
    check("timeout" in message.casefold() or "timed out" in message.casefold(),
          f"timeout message should say what happened, got {message!r}")
    check_eq(case["samples"], [], "timed-out case must not record samples")

    md = md_path.read_text(encoding="utf-8")
    rows = check_md_table(
        md_sections(md)["## Results"],
        ["case", "mode", "n", "median", "mad", "iqr", "ci low", "ci high", "status"],
        "timeout markdown results",
    )
    check_md_row(rows, "slow", ["error", "timeout"], "timeout markdown results")


@test("run.failure_invalid_output")
def run_failure_invalid_output(ctx):
    cfg = ctx.config("run_invalid_output.json")
    result, report, _, _ = run_and_report(
        ctx, ["run", "--config", str(cfg)], report_name="run_invalid_output.json",
        expected_exit=3, what="invalid stdout metric",
    )
    validate_report(report, "run")
    cases = report["cases"]
    check_eq([case["name"] for case in cases],
             ["not_a_number", "negative_number", "nan_value"], "case order")
    offending = {"not_a_number": "not-a-number", "negative_number": "-5", "nan_value": "nan"}
    for case in cases:
        check_eq(case["status"], "error", f"{case['name']}: status")
        check_eq(case["error"]["code"], "invalid_output", f"{case['name']}: error.code")
        check_contains(case["error"]["message"].casefold(), offending[case["name"]].casefold(),
                       f"{case['name']}: invalid_output message must include the offending stdout")
        check_eq(case["samples"], [], f"{case['name']}: failed case must not record samples")
        check_contains(result.stderr, case["name"], "stderr should name each failed case")
        check_contains(result.stdout, case["name"], "stdout summary should name each failed case")
    check_contains(result.stderr, "invalid_output", "stderr should carry the error code")
    check_eq(report["summary"]["cases_failed"], 3, "summary.cases_failed")


@test("run.failure_spawn_failed")
def run_failure_spawn_failed(ctx):
    cfg = ctx.config("run_spawn_failed.json")
    result, report, _, _ = run_and_report(
        ctx, ["run", "--config", str(cfg)], report_name="run_spawn_failed.json",
        expected_exit=3, what="spawn failure",
    )
    validate_report(report, "run")
    check_contains(result.stderr, "missing_binary", "stderr should name the failed case")
    check_contains(result.stderr, "spawn_failed", "stderr should carry the error code")
    case = report["cases"][0]
    check_eq(case["status"], "error", "case.status")
    error = case["error"]
    check_eq(error["code"], "spawn_failed", "error.code")
    check_contains(error["message"], "/nonexistent/benchlab-no-such-binary-xyz",
                   "spawn_failed message must name the command that could not be started")
    check_eq(case["samples"], [], "failed case must not record samples")


@test("run.continue_after_failure")
def run_continue_after_failure(ctx):
    cfg = ctx.config("run_mixed.json")
    result, report, _, md_path = run_and_report(
        ctx, ["run", "--config", str(cfg)], report_name="run_mixed.json",
        md_name="run_mixed.md", expected_exit=3, what="mixed success/failure run",
    )
    validate_report(report, "run")
    check_eq([case["name"] for case in report["cases"]], ["bad_case", "good_case"],
             "both cases must be reported, in config order")
    bad, good = report["cases"]
    check_eq(bad["status"], "error", "bad_case.status")
    check_eq(bad["error"]["code"], "child_exit", "bad_case error code")
    check_contains(bad["error"]["message"], "mixed-marker", "bad_case message should include child stderr")
    check_eq(good["status"], "ok", "good_case must still run after a failure")
    check_eq(good["samples"], [1000.0, 1000.0], "good_case samples")
    check_eq(report["summary"]["cases_total"], 2, "summary.cases_total")
    check_eq(report["summary"]["cases_ok"], 1, "summary.cases_ok")
    check_eq(report["summary"]["cases_failed"], 1, "summary.cases_failed")
    for name in ("bad_case", "good_case"):
        check_contains(result.stdout, name, "stdout summary should name every case")
    check_contains(result.stderr, "bad_case", "stderr should name the failed case")
    check_contains(result.stderr, "child_exit", "stderr should carry the error code")

    md = md_path.read_text(encoding="utf-8")
    rows = check_md_table(
        md_sections(md)["## Results"],
        ["case", "mode", "n", "median", "mad", "iqr", "ci low", "ci high", "status"],
        "mixed markdown results",
    )
    check_md_row(rows, "bad_case", ["error", "child_exit"], "mixed markdown results")
    check_md_row(rows, "good_case", ["ok"], "mixed markdown results")
