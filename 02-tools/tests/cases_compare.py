"""Compare / baseline / decision tests (SPEC sections 6-8)."""

from __future__ import annotations

from harness import (
    ISO_UTC_RE,
    check,
    check_contains,
    check_eq,
    check_md_metadata,
    check_md_row,
    check_md_table,
    check_str,
    expect_exit,
    expect_location,
    expect_stderr_empty,
    expect_stdout_empty,
    load_json_strict,
    md_first_line,
    md_sections,
    run_and_report,
    test,
    validate_baseline,
    validate_report,
)

BASE_1MS = "baseline_1ms.json"
BASE_20MS = "baseline_20ms.json"
BASE_MIXED = "baseline_mixed.json"
BASE_EXTRA = "baseline_extra_case.json"


def _compare(ctx, config_name, baseline_name, *, report_name, md_name=None, extra=(),
             expected_exit, what, timeout=30.0):
    cfg = ctx.config(config_name)
    baseline = ctx.baseline(baseline_name)
    args = ["compare", "--config", str(cfg), "--baseline", str(baseline), *extra]
    result, report, _, md_path = run_and_report(
        ctx, args, report_name=report_name, md_name=md_name,
        expected_exit=expected_exit, timeout=timeout, what=what,
    )
    return cfg, baseline, result, report, md_path


@test("compare.regression_exit_1")
def compare_regression_exit_1(ctx):
    cfg, baseline, result, report, md_path = _compare(
        ctx, "compare_regression.json", BASE_1MS,
        report_name="compare_regression.json", md_name="compare_regression.md",
        expected_exit=1, what="regression compare",
    )
    validate_report(report, "compare")
    expect_stderr_empty(result, "regression compare")
    check_contains(result.stdout, "regression", "stdout summary should contain the overall verdict token")
    check_contains(result.stdout, "metric_band", "stdout summary should name the case")

    check_eq(report["baseline"]["path"], str(baseline), "report.baseline.path")
    check_eq(report["baseline"]["recorded_at"], "2026-12-30T00:00:00Z", "report.baseline.recorded_at")
    check_eq(report["metadata"]["config_path"], str(cfg), "metadata.config_path")
    check_eq(report["metadata"]["seed"], 12345, "metadata.seed")

    decision = report["decision"]
    check_eq(decision["verdict"], "regression", "overall verdict")
    check_eq(decision["regressions"], ["metric_band"], "decision.regressions")
    check_eq(decision["improvements"], [], "decision.improvements")
    check_eq(decision["min_effect"], 0.05, "decision.min_effect default")
    check_eq(decision["alpha"], 0.05, "decision.alpha default")

    case = report["cases"][0]
    check_eq(case["name"], "metric_band", "case.name")
    check_eq(case["decision"]["verdict"], "regression", "per-case decision")
    samples = case["samples"]
    check_eq(len(samples), 8, "candidate sample count")
    for i, sample in enumerate(samples):
        check(20_000_000 <= sample <= 20_004_999,
              f"candidate sample[{i}] should be in the 20 ms band [20000000, 20004999], got {sample!r}")

    comparison = case["comparison"]
    check_eq(comparison["baseline"]["n"], 10, "comparison.baseline.n")
    baseline_median = comparison["baseline"]["median"]
    check(1_000_000 <= baseline_median <= 1_004_999,
          f"comparison.baseline.median should be in the 1 ms band, got {baseline_median!r}")
    check(comparison["relative_effect"] > 10.0,
          f"relative_effect should be ~19 for a 20x slowdown, got {comparison['relative_effect']!r}")
    check(comparison["absolute_effect_ns"] > 10_000_000.0,
          f"absolute_effect_ns should be ~19 ms, got {comparison['absolute_effect_ns']!r}")
    check_eq(comparison["effect_size"]["kind"], "cliffs_delta", "effect_size.kind")
    check(comparison["effect_size"]["value"] > 0.99,
          f"Cliff's delta should be ~1 for completely separated samples, got {comparison['effect_size']['value']!r}")
    check(comparison["p_value"] < 0.05,
          f"a 20x slowdown with n=10/8 must be statistically significant, got p={comparison['p_value']!r}")
    check_str(comparison["test"], "comparison.test")
    check_eq(comparison["alpha"], 0.05, "comparison.alpha")
    check_eq(comparison["min_effect"], 0.05, "comparison.min_effect")

    md = md_path.read_text(encoding="utf-8")
    check_eq(md_first_line(md), "# benchlab compare report", "markdown first line")
    sections = md_sections(md)
    check("## Run metadata" in sections, f"markdown missing '## Run metadata'; headings: {list(sections)}")
    metadata_text = sections["## Run metadata"]
    check_md_metadata(metadata_text, config_path=str(cfg), seed=12345, baseline_path=str(baseline))
    check_contains(metadata_text, report["tool_version"], "markdown metadata should contain the tool version")
    check_contains(metadata_text, report["generated_at"], "markdown metadata should contain generated_at")
    check("## Decision" in sections, f"markdown missing '## Decision'; headings: {list(sections)}")
    decision_text = sections["## Decision"]
    check_contains(decision_text, "regression", "markdown decision section should contain the verdict token")
    check_contains(decision_text.casefold(), "reason", "markdown decision section should contain the reason")
    check("## Results" in sections, f"markdown missing '## Results'; headings: {list(sections)}")
    rows = check_md_table(
        sections["## Results"],
        ["case", "mode", "n", "median", "mad", "iqr", "ci low", "ci high", "status",
         "effect", "p-value", "decision"],
        "compare markdown results",
    )
    check_md_row(rows, "metric_band", ["regression", "ok"], "compare markdown results")


@test("compare.improvement_exit_0")
def compare_improvement_exit_0(ctx):
    _, _, result, report, _ = _compare(
        ctx, "compare_improvement.json", BASE_20MS,
        report_name="compare_improvement.json", expected_exit=0, what="improvement compare",
    )
    validate_report(report, "compare")
    expect_stderr_empty(result, "improvement compare")
    check_contains(result.stdout, "no_regression", "stdout summary should contain the overall verdict token")
    check_contains(result.stdout, "metric_band", "stdout summary should name the case")

    decision = report["decision"]
    check_eq(decision["verdict"], "no_regression", "overall verdict")
    check_eq(decision["regressions"], [], "decision.regressions")
    check_eq(decision["improvements"], ["metric_band"], "decision.improvements")
    check_eq(report["summary"]["improvements"], 1, "summary.improvements")

    case = report["cases"][0]
    check_eq(case["decision"]["verdict"], "improvement", "per-case decision")
    comparison = case["comparison"]
    check(comparison["relative_effect"] < -0.5,
          f"relative_effect should be ~-0.95, got {comparison['relative_effect']!r}")
    check(comparison["absolute_effect_ns"] < -10_000_000.0,
          f"absolute_effect_ns should be ~-19 ms, got {comparison['absolute_effect_ns']!r}")
    check(comparison["effect_size"]["value"] < -0.99,
          f"Cliff's delta should be ~-1 for a complete speedup, got {comparison['effect_size']['value']!r}")
    check(comparison["p_value"] < 0.05,
          f"a 20x speedup with n=10/8 must be statistically significant, got p={comparison['p_value']!r}")
    check(20_000_000 <= comparison["baseline"]["median"] <= 20_004_999,
          "comparison.baseline.median should come from the 20 ms baseline")


@test("compare.no_change_exit_0")
def compare_no_change_exit_0(ctx):
    _, _, result, report, _ = _compare(
        ctx, "compare_no_change.json", BASE_1MS,
        report_name="compare_no_change.json", expected_exit=0, what="no-change compare",
    )
    validate_report(report, "compare")
    expect_stderr_empty(result, "no-change compare")
    check_contains(result.stdout, "no_regression", "stdout summary should contain the overall verdict token")

    decision = report["decision"]
    check_eq(decision["verdict"], "no_regression", "overall verdict")
    check_eq(decision["regressions"], [], "decision.regressions")
    check_eq(decision["improvements"], [], "decision.improvements")
    check_eq(report["summary"]["no_change"], 1, "summary.no_change")

    case = report["cases"][0]
    check_eq(case["decision"]["verdict"], "no_change", "per-case decision")
    relative = case["comparison"]["relative_effect"]
    check(abs(relative) < 0.05,
          f"candidate and baseline medians are both in the 1 ms band, so |relative_effect| < 0.05; got {relative!r}")


@test("compare.min_effect_config")
def compare_min_effect_config(ctx):
    _, _, result, report, _ = _compare(
        ctx, "compare_min_effect_high.json", BASE_1MS,
        report_name="compare_min_effect_high.json", expected_exit=0,
        what="compare with a high configured min_effect",
    )
    validate_report(report, "compare")
    expect_stderr_empty(result, "compare with a high configured min_effect")
    check_contains(result.stdout, "no_regression", "stdout summary should contain the overall verdict token")

    decision = report["decision"]
    check_eq(decision["verdict"], "no_regression", "overall verdict")
    check_eq(decision["min_effect"], 100, "decision.min_effect from config")
    case = report["cases"][0]
    check_eq(case["decision"]["verdict"], "no_change",
             "the practical threshold (100 = 10000%) is not met, so the 20x slowdown is no_change")
    comparison = case["comparison"]
    check_eq(comparison["min_effect"], 100, "comparison.min_effect from config")
    check(10.0 < comparison["relative_effect"] < 100.0,
          f"relative_effect should be ~19, got {comparison['relative_effect']!r}")


@test("compare.min_effect_cli_override")
def compare_min_effect_cli_override(ctx):
    _, _, result, report, _ = _compare(
        ctx, "compare_min_effect_high.json", BASE_1MS,
        report_name="compare_min_effect_override.json",
        extra=("--min-effect", "0.05"), expected_exit=1,
        what="compare with --min-effect overriding the config",
    )
    validate_report(report, "compare")
    expect_stderr_empty(result, "compare with --min-effect overriding the config")
    decision = report["decision"]
    check_eq(decision["verdict"], "regression", "overall verdict")
    check_eq(decision["min_effect"], 0.05, "--min-effect must override config decision.min_effect")
    case = report["cases"][0]
    check_eq(case["decision"]["verdict"], "regression", "per-case decision")
    check_eq(case["comparison"]["min_effect"], 0.05, "comparison.min_effect must reflect the override")


@test("compare.alpha_and_seed_cli")
def compare_alpha_and_seed_cli(ctx):
    _, _, result, report, _ = _compare(
        ctx, "compare_regression.json", BASE_1MS,
        report_name="compare_alpha_seed.json",
        extra=("--alpha", "0.04", "--seed", "99"), expected_exit=1,
        what="compare with --alpha and --seed",
    )
    validate_report(report, "compare")
    expect_stderr_empty(result, "compare with --alpha and --seed")
    decision = report["decision"]
    check_eq(decision["verdict"], "regression", "overall verdict")
    check_eq(decision["alpha"], 0.04, "decision.alpha from --alpha")
    check_eq(report["metadata"]["seed"], 99, "metadata.seed from --seed")
    comparison = report["cases"][0]["comparison"]
    check_eq(comparison["alpha"], 0.04, "comparison.alpha from --alpha")
    check(comparison["p_value"] < 0.04,
          f"the separated 20x slowdown should still be significant at alpha=0.04, got p={comparison['p_value']!r}")


@test("compare.insufficient_samples_no_regression")
def compare_insufficient_samples_no_regression(ctx):
    _, _, result, report, _ = _compare(
        ctx, "compare_insufficient.json", BASE_1MS,
        report_name="compare_insufficient.json", expected_exit=0,
        what="compare with one candidate sample",
    )
    validate_report(report, "compare")
    expect_stderr_empty(result, "compare with one candidate sample")
    check_contains(result.stdout, "no_regression", "stdout summary should contain the overall verdict token")

    decision = report["decision"]
    check_eq(decision["verdict"], "no_regression", "overall verdict")
    check_eq(decision["regressions"], [], "a single sample must never be declared a regression")
    case = report["cases"][0]
    check_eq(case["repetitions"], 1, "case.repetitions")
    check_eq(case["summary"]["n"], 1, "candidate summary.n")
    check_eq(case["decision"]["verdict"], "noise",
             "a practical 20x difference with n=1 on one side is noise, not a regression")
    comparison = case["comparison"]
    check_eq(comparison["p_value"], 1.0, "p_value must be exactly 1.0 when either side has < 2 samples")
    check_eq(comparison["baseline"]["n"], 10, "comparison.baseline.n")
    check(comparison["relative_effect"] > 10.0,
          f"relative_effect should be ~19, got {comparison['relative_effect']!r}")
    check(comparison["effect_size"]["value"] > 0.99,
          "Cliff's delta should be ~1 for a single 20 ms candidate sample vs a 1 ms baseline band")
    check_eq(report["summary"]["noise"], 1, "summary.noise")


@test("compare.baseline_extra_cases_ignored")
def compare_baseline_extra_cases_ignored(ctx):
    _, _, result, report, _ = _compare(
        ctx, "compare_regression.json", BASE_EXTRA,
        report_name="compare_extra_baseline.json", expected_exit=1,
        what="compare against a baseline with extra cases",
    )
    validate_report(report, "compare")
    expect_stderr_empty(result, "compare against a baseline with extra cases")
    check_eq(report["decision"]["verdict"], "regression", "overall verdict")
    check_eq(len(report["cases"]), 1, "only config cases are reported")
    check_eq(report["cases"][0]["comparison"]["baseline"]["n"], 10, "matched baseline case sample count")


@test("compare.baseline_missing_case")
def compare_baseline_missing_case(ctx):
    cfg = ctx.config("compare_regression.json")
    bad = ctx.bad_baseline("missing_case.json")
    report_path = ctx.tmp_path("missing_baseline_case_report.json")
    result = ctx.run(["compare", "--config", str(cfg), "--baseline", str(bad),
                      "--report-json", str(report_path)])
    expect_exit(result, 2, "baseline missing a case")
    expect_stdout_empty(result, "baseline missing a case")
    check_contains(result.stderr, str(bad), "missing-case diagnostic should name the baseline path")
    check_contains(result.stderr, "metric_band", "missing-case diagnostic should name the missing case")
    check(not report_path.exists(), "a baseline input error must not write a report")


@test("compare.baseline_invalid_json")
def compare_baseline_invalid_json(ctx):
    cfg = ctx.config("compare_regression.json")
    bad = ctx.bad_baseline("invalid_json.json")
    report_path = ctx.tmp_path("invalid_baseline_json_report.json")
    result = ctx.run(["compare", "--config", str(cfg), "--baseline", str(bad),
                      "--report-json", str(report_path)])
    expect_exit(result, 2, "baseline with invalid JSON")
    expect_stdout_empty(result, "baseline with invalid JSON")
    expect_location(result, bad, line=5, tokens_ci=("invalid json",),
                    what="baseline with invalid JSON")
    check(not report_path.exists(), "a baseline syntax error must not write a report")


@test("compare.baseline_schema_errors")
def compare_baseline_schema_errors(ctx):
    cfg = ctx.config("compare_regression.json")
    cases = [
        ("wrong_kind.json", 3, None, ("kind",)),
        ("unsupported_version.json", 2, None, ("schema_version",)),
        ("empty_samples.json", 5, None, ("samples", "metric_band")),
        ("non_numeric_sample.json", 5, None, ("metric_band",)),
        ("negative_sample.json", 5, None, ("metric_band",)),
        ("cases_not_array.json", 4, None, ("cases",)),
        ("samples_missing.json", 5, None, ("samples", "metric_band")),
        ("duplicate_case.json", None, {5, 6}, ("metric_band",)),
        ("not_an_object.json", 1, None, ("object",)),
    ]
    for name, line, line_set, tokens in cases:
        what = f"malformed baseline ({name})"
        bad = ctx.bad_baseline(name)
        report_path = ctx.tmp_path(f"bad_baseline_{name}.report.json")
        result = ctx.run(["compare", "--config", str(cfg), "--baseline", str(bad),
                          "--report-json", str(report_path)])
        expect_exit(result, 2, what)
        expect_stdout_empty(result, what)
        expect_location(result, bad, line=line, line_set=line_set, tokens=tokens, what=what)
        check(not report_path.exists(), f"{what}: a baseline input error must not write a report")


@test("compare.baseline_zero_median")
def compare_baseline_zero_median(ctx):
    cfg = ctx.config("compare_regression.json")
    bad = ctx.bad_baseline("zero_median.json")
    report_path = ctx.tmp_path("zero_median_baseline_report.json")
    result = ctx.run(["compare", "--config", str(cfg), "--baseline", str(bad),
                      "--report-json", str(report_path)])
    expect_exit(result, 2, "baseline with zero median")
    expect_stdout_empty(result, "baseline with zero median")
    location = expect_location(result, bad, line=5, tokens=("metric_band",),
                               what="baseline with zero median")
    lowered = location.msg.casefold()
    check("median" in lowered or "positive" in lowered,
          f"zero-median diagnostic should say the median must be positive, got {location.msg!r}")
    check(not report_path.exists(), "a baseline input error must not write a report")


@test("compare.failure_precedence")
def compare_failure_precedence(ctx):
    result, report, _, md_path = run_and_report(
        ctx,
        ["compare", "--config", str(ctx.config("compare_error_precedence.json")),
         "--baseline", str(ctx.baseline(BASE_MIXED))],
        report_name="compare_error_precedence.json", md_name="compare_error_precedence.md",
        expected_exit=3, timeout=45.0, what="compare with a failed case",
    )
    # The bound also covers the eight runs of the first case, which can be slow on a busy machine.
    check(result.elapsed < 30.0,
          f"timeout not enforced promptly: benchlab took {result.elapsed:.2f}s for a 250 ms timeout "
          f"against a child that would sleep 60 s")
    validate_report(report, "compare")
    check_contains(result.stderr, "slow", "stderr should name the failed case")
    check_contains(result.stderr, "timeout", "stderr should carry the error code")
    for token in ("error", "metric_band", "slow"):
        check_contains(result.stdout, token, "stdout summary should contain the verdict and every case name")

    decision = report["decision"]
    check_eq(decision["verdict"], "error",
             "a failed case takes precedence over a regression in the overall verdict")
    check_eq(decision["regressions"], ["metric_band"],
             "the regression case must still be classified and listed")
    check_eq(report["summary"]["cases_total"], 2, "summary.cases_total")
    check_eq(report["summary"]["cases_ok"], 1, "summary.cases_ok")
    check_eq(report["summary"]["cases_failed"], 1, "summary.cases_failed")
    check_eq(report["summary"]["regressions"], 1, "summary.regressions")
    check_eq([case["name"] for case in report["cases"]], ["metric_band", "slow"], "case order")

    good_case, bad_case = report["cases"]
    check_eq(good_case["status"], "ok", "metric_band status")
    check_eq(good_case["decision"]["verdict"], "regression", "metric_band decision")
    check(isinstance(good_case["comparison"], dict), "metric_band should still have a comparison block")
    check_eq(bad_case["status"], "error", "slow status")
    check_eq(bad_case["error"]["code"], "timeout", "slow error code")
    check_eq(bad_case["samples"], [], "timed-out case must not record samples")

    md = md_path.read_text(encoding="utf-8")
    check_eq(md_first_line(md), "# benchlab compare report", "markdown first line")
    sections = md_sections(md)
    check("## Decision" in sections, "markdown decision section")
    check_contains(sections["## Decision"], "error", "markdown decision section should contain the verdict token")
    rows = check_md_table(
        sections["## Results"],
        ["case", "mode", "n", "median", "mad", "iqr", "ci low", "ci high", "status",
         "effect", "p-value", "decision"],
        "compare failure markdown results",
    )
    check_md_row(rows, "metric_band", ["regression", "ok"], "compare failure markdown results")
    check_md_row(rows, "slow", ["error", "timeout"], "compare failure markdown results")


@test("record.success")
def record_success(ctx):
    cfg = ctx.config("run_basic.json")
    baseline_path = ctx.tmp_path("recorded_baseline.json")
    report_path = ctx.tmp_path("record_report.json")
    md_path = ctx.tmp_path("record_report.md")
    result = ctx.run([
        "record", "--config", str(cfg), "--baseline", str(baseline_path),
        "--report-json", str(report_path), "--report-md", str(md_path),
    ])
    expect_exit(result, 0, "record run")
    expect_stderr_empty(result, "record run")
    check_contains(result.stdout, "metric_stdout", "record stdout summary should name the case")
    check(baseline_path.is_file(), "record must write the baseline file")
    check(report_path.is_file(), "record must write a requested JSON report")
    check(md_path.is_file(), "record must write a requested Markdown report")

    baseline = load_json_strict(baseline_path)
    validate_baseline(baseline)
    check_eq(baseline["metadata"]["config_path"], str(cfg), "baseline.metadata.config_path")
    check_eq(baseline["metadata"]["seed"], 12345, "baseline.metadata.seed")
    bcase = baseline["cases"][0]
    check_eq(bcase["name"], "metric_stdout", "baseline case name")
    check_eq(bcase["mode"], "subprocess", "baseline case mode")
    check_eq(bcase["samples"], [1000000.0] * 4, "baseline samples")
    check_eq(bcase["summary"]["n"], 4, "baseline summary.n")
    check_eq(bcase["summary"]["median"], 1000000.0, "baseline summary.median")

    report = load_json_strict(report_path)
    validate_report(report, "record")
    check(report["baseline"] is None, "record report.baseline must be null")
    check(report["decision"] is None, "record report.decision must be null")
    check_eq(report["cases"][0]["samples"], [1000000.0] * 4, "record report samples")

    md = md_path.read_text(encoding="utf-8")
    check_eq(md_first_line(md), "# benchlab record report", "markdown first line")
    sections = md_sections(md)
    check("## Run metadata" in sections, "record markdown metadata section")
    check_md_metadata(sections["## Run metadata"], config_path=str(cfg), seed=12345)
    rows = check_md_table(
        sections["## Results"],
        ["case", "mode", "n", "median", "mad", "iqr", "ci low", "ci high", "status"],
        "record markdown results",
    )
    check_md_row(rows, "metric_stdout", ["ok"], "record markdown results")


@test("record.failure_preserves_baseline")
def record_failure_preserves_baseline(ctx):
    cfg = ctx.config("run_child_exit.json")
    sentinel_path = ctx.tmp_path("existing_baseline.json")
    sentinel = '{"schema_version": 1, "kind": "baseline", "sentinel": true}\n'
    sentinel_path.write_text(sentinel, encoding="utf-8")
    fresh_path = ctx.tmp_path("fresh_baseline.json")
    report_path = ctx.tmp_path("record_failure_report.json")

    result = ctx.run([
        "record", "--config", str(cfg), "--baseline", str(sentinel_path),
        "--report-json", str(report_path),
    ])
    expect_exit(result, 3, "failing record run")
    check_contains(result.stderr, "failing", "record failure stderr should name the failed case")
    check_contains(result.stderr, "child_exit", "record failure stderr should carry the error code")
    check_contains(result.stdout, "failing", "record stdout summary should name the failed case")
    check_eq(sentinel_path.read_text(encoding="utf-8"), sentinel,
             "a failed record must not modify an existing baseline file")
    check(report_path.is_file(), "record must still write a requested report on exit 3")
    report = load_json_strict(report_path)
    validate_report(report, "record")
    check_eq(report["exit_code"], 3, "record failure report.exit_code")
    check_eq(report["cases"][0]["error"]["code"], "child_exit", "record failure case error code")

    second = ctx.run(["record", "--config", str(cfg), "--baseline", str(fresh_path)])
    expect_exit(second, 3, "failing record run with a fresh baseline path")
    check_contains(second.stderr, "failing", "record failure stderr should name the failed case")
    check(not fresh_path.exists(), "a failed record must not create a new baseline file")


@test("record.roundtrip")
def record_roundtrip(ctx):
    seed_cfg = ctx.config("compare_no_change.json")
    baseline_path = ctx.tmp_path("roundtrip_baseline.json")

    recorded = ctx.run(["record", "--config", str(seed_cfg), "--baseline", str(baseline_path)])
    expect_exit(recorded, 0, "record for roundtrip")
    expect_stderr_empty(recorded, "record for roundtrip")
    check_contains(recorded.stdout, "metric_band", "record stdout summary should name the case")
    baseline = load_json_strict(baseline_path)
    validate_baseline(baseline)
    recorded_samples = baseline["cases"][0]["samples"]
    check_eq(len(recorded_samples), 8, "recorded baseline sample count")
    for i, sample in enumerate(recorded_samples):
        check(1_000_000 <= sample <= 1_004_999,
              f"recorded baseline sample[{i}] should be in the 1 ms band, got {sample!r}")

    reg_result, reg_report, _, _ = run_and_report(
        ctx,
        ["compare", "--config", str(ctx.config("compare_regression.json")),
         "--baseline", str(baseline_path)],
        report_name="roundtrip_regression.json", expected_exit=1,
        what="roundtrip regression compare",
    )
    validate_report(reg_report, "compare")
    expect_stderr_empty(reg_result, "roundtrip regression compare")
    check_eq(reg_report["decision"]["verdict"], "regression", "roundtrip regression verdict")
    reg_comparison = reg_report["cases"][0]["comparison"]
    check_eq(reg_comparison["baseline"]["n"], 8, "roundtrip baseline sample count")
    check(1_000_000 <= reg_comparison["baseline"]["median"] <= 1_004_999,
          "roundtrip baseline median should come from the recorded 1 ms band")
    check(reg_comparison["relative_effect"] > 10.0, "roundtrip regression relative_effect")
    recorded_at = reg_report["baseline"]["recorded_at"]
    check(isinstance(recorded_at, str) and ISO_UTC_RE.match(recorded_at) is not None,
          f"a recorded baseline's recorded_at must be surfaced in the compare report, got {recorded_at!r}")

    same_result, same_report, _, _ = run_and_report(
        ctx,
        ["compare", "--config", str(seed_cfg), "--baseline", str(baseline_path)],
        report_name="roundtrip_same.json", expected_exit=0,
        what="roundtrip no-change compare",
    )
    validate_report(same_report, "compare")
    expect_stderr_empty(same_result, "roundtrip no-change compare")
    check_eq(same_report["decision"]["verdict"], "no_regression", "roundtrip no-change verdict")
    same_case = same_report["cases"][0]
    check_eq(same_case["decision"]["verdict"], "no_change", "roundtrip same-band decision")
    check(abs(same_case["comparison"]["relative_effect"]) < 0.05,
          "two 1 ms bands must stay below the 5% practical threshold")
