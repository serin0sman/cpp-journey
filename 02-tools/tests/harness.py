"""Shared helpers for the benchlab Level 2 acceptance suite.

Python 3 standard library only. These tests are black-box: they run the
`benchlab` executable and inspect stdout, stderr, exit status, reports and
baselines. The contract they check is docs/SPEC.md.
"""

from __future__ import annotations

import json
import math
import os
import re
import subprocess
import time
from dataclasses import dataclass
from pathlib import Path

# ---------------------------------------------------------------------------
# Registry
# ---------------------------------------------------------------------------

TESTS: dict[str, object] = {}


class Failure(Exception):
    """A contract failure with a human-readable explanation."""


def test(test_id: str):
    def decorator(func):
        if test_id in TESTS:
            raise RuntimeError(f"duplicate acceptance test id: {test_id}")
        TESTS[test_id] = func
        return func

    return decorator


# ---------------------------------------------------------------------------
# Assertion helpers
# ---------------------------------------------------------------------------

def check(condition, message: str) -> None:
    if not condition:
        raise Failure(message)


def check_eq(actual, expected, what: str) -> None:
    if actual != expected:
        raise Failure(f"{what}: expected {expected!r}, got {actual!r}")


def check_in(item, container, what: str) -> None:
    if item not in container:
        raise Failure(f"{what}: {item!r} not in {container!r}")


def check_true(condition, what: str) -> None:
    check(bool(condition), what)


def check_contains(haystack: str, needle: str, what: str, *, casefold: bool = False) -> None:
    if casefold:
        ok = haystack.casefold().find(needle.casefold()) >= 0
    else:
        ok = needle in haystack
    if not ok:
        raise Failure(f"{what}: expected to find {needle!r} in {haystack[:2000]!r}")


# ---------------------------------------------------------------------------
# Small type predicates
# ---------------------------------------------------------------------------

def is_number(value) -> bool:
    return isinstance(value, (int, float)) and not isinstance(value, bool) and math.isfinite(value)


def is_int(value) -> bool:
    return isinstance(value, int) and not isinstance(value, bool)


def is_str(value) -> bool:
    return isinstance(value, str)


def is_nonempty_str(value) -> bool:
    return isinstance(value, str) and value.strip() != ""


def check_number(value, what: str) -> None:
    check(is_number(value), f"{what}: expected a finite number, got {value!r}")


def check_int(value, what: str, *, minimum: int | None = None) -> None:
    check(is_int(value), f"{what}: expected an integer, got {value!r}")
    if minimum is not None:
        check(value >= minimum, f"{what}: expected >= {minimum}, got {value!r}")


def check_str(value, what: str) -> None:
    check(is_nonempty_str(value), f"{what}: expected a non-empty string, got {value!r}")


# ---------------------------------------------------------------------------
# JSON / regex constants
# ---------------------------------------------------------------------------

ISO_UTC_RE = re.compile(r"^\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}(?:\.\d+)?Z$")
SEMVER_RE = re.compile(r"^\d+\.\d+\.\d+$")
VERSION_LINE_RE = re.compile(r"^benchlab (\S+)$")

LOCATION_RE = re.compile(r"benchlab: error: (?P<path>.+?):(?P<line>\d+):(?P<col>\d+): (?P<msg>.*)")

DECISION_VERDICTS = ("regression", "improvement", "no_change", "noise")
OVERALL_VERDICTS = ("regression", "no_regression", "error")
ERROR_CODES = (
    "spawn_failed",
    "timeout",
    "child_exit",
    "child_signal",
    "invalid_output",
    "callable_threw",
)
METADATA_LABELS = ("tool version", "generated at", "command", "config", "seed", "build")
COMPARE_METADATA_LABELS = ("baseline", "min effect", "alpha")


def load_json_strict(path) -> object:
    """Load JSON, rejecting NaN/Infinity (which Python accepts but RFC 8259 does not)."""
    path = Path(path)

    def reject_constant(token: str):
        raise Failure(f"{path}: non-finite JSON constant {token!r} in report/baseline")

    raw = path.read_text(encoding="utf-8")
    try:
        return json.loads(raw, parse_constant=reject_constant)
    except Failure:
        raise
    except json.JSONDecodeError as exc:
        raise Failure(f"{path}: not valid JSON: {exc}") from exc


def write_json(path, value) -> None:
    Path(path).write_text(json.dumps(value, indent=2) + "\n", encoding="utf-8")


def read_text(path) -> str:
    return Path(path).read_text(encoding="utf-8")


# ---------------------------------------------------------------------------
# Running benchlab
# ---------------------------------------------------------------------------

@dataclass
class Result:
    returncode: int | None
    stdout: str
    stderr: str
    elapsed: float
    timed_out: bool


def describe(result: Result) -> str:
    return (
        f"exit={result.returncode} timed_out={result.timed_out} elapsed={result.elapsed:.2f}s\n"
        f"  stdout={result.stdout[:700]!r}\n"
        f"  stderr={result.stderr[:1400]!r}"
    )


class Ctx:
    def __init__(self, benchlab: Path, module_root: Path, tmp: Path):
        self.benchlab = benchlab
        self.module_root = module_root
        self.fixtures = module_root / "tests" / "fixtures"
        self.tmp = tmp

    # -- fixture / temp helpers ---------------------------------------------
    def fixture(self, relative: str) -> Path:
        return self.fixtures / relative

    def config(self, name: str) -> Path:
        return self.fixtures / "configs" / name

    def bad_config(self, name: str) -> Path:
        return self.fixtures / "bad_configs" / name

    def baseline(self, name: str) -> Path:
        return self.fixtures / "baselines" / name

    def bad_baseline(self, name: str) -> Path:
        return self.fixtures / "baselines" / "bad" / name

    def workload(self, name: str) -> Path:
        return self.fixtures / "workloads" / name

    def tmp_path(self, name: str) -> Path:
        return self.tmp / name

    # -- execution -----------------------------------------------------------
    def run(self, args, *, cwd=None, env=None, timeout: float = 30.0) -> Result:
        argv = [str(self.benchlab)] + [str(arg) for arg in args]
        # benchlab passes its environment on to the Python workloads, so settings such as
        # PYTHONIOENCODING in the caller's shell would change what they print.
        child_env = {k: v for k, v in os.environ.items() if not k.startswith("PYTHON")}
        if env:
            child_env.update({str(k): str(v) for k, v in env.items()})
        workdir = str(cwd if cwd is not None else self.module_root)
        started = time.monotonic()
        try:
            completed = subprocess.run(
                argv,
                cwd=workdir,
                env=child_env,
                capture_output=True,
                text=True,
                errors="replace",
                timeout=timeout,
            )
        except subprocess.TimeoutExpired as exc:
            elapsed = time.monotonic() - started
            stdout = exc.stdout if isinstance(exc.stdout, str) else (exc.stdout or b"").decode("utf-8", "replace")
            stderr = exc.stderr if isinstance(exc.stderr, str) else (exc.stderr or b"").decode("utf-8", "replace")
            return Result(None, stdout, stderr, elapsed, True)
        return Result(completed.returncode, completed.stdout, completed.stderr,
                      time.monotonic() - started, False)


def expect_exit(result: Result, expected: int, what: str) -> Result:
    if result.timed_out:
        raise Failure(f"{what}: timed out after {result.elapsed:.1f}s (expected exit {expected})\n{describe(result)}")
    if result.returncode != expected:
        raise Failure(f"{what}: expected exit {expected}, got {result.returncode}\n{describe(result)}")
    return result


def expect_stdout_empty(result: Result, what: str) -> None:
    check(result.stdout == "", f"{what}: expected empty stdout on error, got {result.stdout[:800]!r}")


def expect_stderr_empty(result: Result, what: str) -> None:
    check(result.stderr == "", f"{what}: expected empty stderr on success, got {result.stderr[:1200]!r}")


# ---------------------------------------------------------------------------
# Diagnostics: location-bearing errors
# ---------------------------------------------------------------------------

@dataclass
class Location:
    path: str
    line: int
    col: int
    msg: str


def parse_locations(stderr: str, path: str | None = None) -> list[Location]:
    found = []
    for raw_line in stderr.splitlines():
        match = LOCATION_RE.search(raw_line)
        if not match:
            continue
        loc = Location(match.group("path"), int(match.group("line")), int(match.group("col")),
                       match.group("msg"))
        if path is None or loc.path == str(path):
            found.append(loc)
    return found


def expect_location(result: Result, path: Path | str, *, line: int | None = None,
                    line_set=None, tokens=(), tokens_ci=(), what: str = "diagnostic") -> Location:
    """Require a `path:line:col: message` diagnostic satisfying the constraints."""
    path = str(path)
    locations = parse_locations(result.stderr, path)
    if not locations:
        any_locs = parse_locations(result.stderr)
        raise Failure(
            f"{what}: no location-bearing diagnostic for {path!r}\n"
            f"  parsed locations: {any_locs!r}\n{describe(result)}"
        )
    candidates = locations
    if line is not None:
        candidates = [loc for loc in candidates if loc.line == line]
    if line_set is not None:
        candidates = [loc for loc in candidates if loc.line in set(line_set)]
    for token in tokens:
        candidates = [loc for loc in candidates if token in loc.msg]
    for token in tokens_ci:
        candidates = [loc for loc in candidates if token.casefold() in loc.msg.casefold()]
    if not candidates:
        raise Failure(
            f"{what}: diagnostics for {path!r} do not satisfy "
            f"line={line} line_set={line_set} tokens={tokens!r} tokens_ci={tokens_ci!r}\n"
            f"  parsed locations: {locations!r}\n{describe(result)}"
        )
    return candidates[0]


# ---------------------------------------------------------------------------
# Report / baseline contract validators (docs/SPEC.md sections 7-8)
# ---------------------------------------------------------------------------

def validate_metadata(metadata, context: str) -> None:
    check(isinstance(metadata, dict), f"{context}.metadata: expected object, got {metadata!r}")
    check_str(metadata.get("benchlab_version"), f"{context}.metadata.benchlab_version")

    build = metadata.get("build")
    check(isinstance(build, dict), f"{context}.metadata.build: expected object, got {build!r}")
    check_str(build.get("type"), f"{context}.metadata.build.type")
    check_str(build.get("compiler"), f"{context}.metadata.build.compiler")

    host = metadata.get("host")
    check(isinstance(host, dict), f"{context}.metadata.host: expected object, got {host!r}")
    check_str(host.get("os"), f"{context}.metadata.host.os")
    check_str(host.get("arch"), f"{context}.metadata.host.arch")
    check_int(host.get("cpu_count"), f"{context}.metadata.host.cpu_count", minimum=1)

    command_line = metadata.get("command_line")
    check(isinstance(command_line, list) and command_line, f"{context}.metadata.command_line: expected non-empty array, got {command_line!r}")
    for i, arg in enumerate(command_line):
        check_str(arg, f"{context}.metadata.command_line[{i}]")

    check_str(metadata.get("config_path"), f"{context}.metadata.config_path")
    check_int(metadata.get("seed"), f"{context}.metadata.seed", minimum=0)


def validate_summary(summary, context: str) -> None:
    check(isinstance(summary, dict), f"{context}: expected object, got {summary!r}")
    check_int(summary.get("n"), f"{context}.n", minimum=1)
    for key in ("median", "mad", "iqr", "min", "max", "ci_low", "ci_high"):
        check_number(summary.get(key), f"{context}.{key}")
    check(summary["min"] <= summary["median"] <= summary["max"],
          f"{context}: median {summary['median']!r} not within [{summary['min']!r}, {summary['max']!r}]")
    check(summary["mad"] >= 0, f"{context}.mad: expected >= 0, got {summary['mad']!r}")
    check(summary["iqr"] >= 0, f"{context}.iqr: expected >= 0, got {summary['iqr']!r}")
    check(summary["ci_low"] <= summary["ci_high"],
          f"{context}: ci_low {summary['ci_low']!r} > ci_high {summary['ci_high']!r}")


def _expected_verdict(relative_effect: float, p_value: float, alpha: float, min_effect: float,
                      n_base: int, n_cand: int) -> str:
    """Recompute the decision from reported quantities using docs/SPEC.md section 7.3."""
    statistically_significant = (p_value < alpha) and n_base >= 2 and n_cand >= 2
    practically_slower = relative_effect > 0 and relative_effect >= min_effect
    practically_faster = relative_effect < 0 and relative_effect <= -min_effect
    if practically_slower and statistically_significant:
        return "regression"
    if practically_faster and statistically_significant:
        return "improvement"
    if practically_slower or practically_faster:
        return "noise"
    return "no_change"


def validate_comparison(case: dict, context: str) -> None:
    comparison = case.get("comparison")
    check(isinstance(comparison, dict), f"{context}.comparison: expected object, got {comparison!r}")

    baseline = comparison.get("baseline")
    check(isinstance(baseline, dict), f"{context}.comparison.baseline: expected object, got {baseline!r}")
    check_int(baseline.get("n"), f"{context}.comparison.baseline.n", minimum=1)
    for key in ("median", "mad", "iqr", "ci_low", "ci_high"):
        check_number(baseline.get(key), f"{context}.comparison.baseline.{key}")
    check(baseline["median"] > 0, f"{context}.comparison.baseline.median: must be > 0, got {baseline['median']!r}")
    check(baseline["mad"] >= 0, f"{context}.comparison.baseline.mad: expected >= 0")
    check(baseline["iqr"] >= 0, f"{context}.comparison.baseline.iqr: expected >= 0")
    check(baseline["ci_low"] <= baseline["ci_high"], f"{context}.comparison.baseline: ci_low > ci_high")

    relative = comparison.get("relative_effect")
    absolute = comparison.get("absolute_effect_ns")
    check_number(relative, f"{context}.comparison.relative_effect")
    check_number(absolute, f"{context}.comparison.absolute_effect_ns")

    effect_size = comparison.get("effect_size")
    check(isinstance(effect_size, dict), f"{context}.comparison.effect_size: expected object, got {effect_size!r}")
    check_eq(effect_size.get("kind"), "cliffs_delta", f"{context}.comparison.effect_size.kind")
    delta = effect_size.get("value")
    check_number(delta, f"{context}.comparison.effect_size.value")
    check(-1.0 - 1e-9 <= delta <= 1.0 + 1e-9, f"{context}.comparison.effect_size.value: Cliff's delta must be in [-1, 1], got {delta!r}")

    check_str(comparison.get("test"), f"{context}.comparison.test")
    p_value = comparison.get("p_value")
    check_number(p_value, f"{context}.comparison.p_value")
    check(0.0 <= p_value <= 1.0, f"{context}.comparison.p_value: must be in [0, 1], got {p_value!r}")

    alpha = comparison.get("alpha")
    min_effect = comparison.get("min_effect")
    check_number(alpha, f"{context}.comparison.alpha")
    check_number(min_effect, f"{context}.comparison.min_effect")

    summary = case["summary"]
    n_cand = summary["n"]
    n_base = baseline["n"]

    # SPEC 7.2: with fewer than 2 samples on either side the p-value is exactly 1.0.
    if n_base < 2 or n_cand < 2:
        check_eq(p_value, 1.0, f"{context}.comparison.p_value with n_base={n_base}, n_cand={n_cand}")

    # SPEC 8.4: relative/absolute effect must be consistent with the reported medians.
    cand_median = summary["median"]
    base_median = baseline["median"]
    expected_relative = (cand_median - base_median) / base_median
    expected_absolute = cand_median - base_median
    tol_rel = 1e-6 * max(1.0, abs(expected_relative))
    check(abs(relative - expected_relative) <= tol_rel,
          f"{context}.comparison.relative_effect: {relative!r} != ({cand_median!r} - {base_median!r}) / {base_median!r} = {expected_relative!r}")
    tol_abs = 1e-6 * max(1.0, abs(expected_absolute))
    check(abs(absolute - expected_absolute) <= tol_abs,
          f"{context}.comparison.absolute_effect_ns: {absolute!r} != {cand_median!r} - {base_median!r} = {expected_absolute!r}")

    # SPEC 7.3: the decision must follow from the reported evidence.
    decision = case.get("decision")
    check(isinstance(decision, dict), f"{context}.decision: expected object on a successful compare case, got {decision!r}")
    verdict = decision.get("verdict")
    check_in(verdict, DECISION_VERDICTS, f"{context}.decision.verdict")
    check_str(decision.get("reason"), f"{context}.decision.reason")
    expected = _expected_verdict(relative, p_value, alpha, min_effect, n_base, n_cand)
    check_eq(verdict, expected,
             f"{context}.decision.verdict given relative_effect={relative!r}, p_value={p_value!r}, "
             f"alpha={alpha!r}, min_effect={min_effect!r}, n_base={n_base}, n_cand={n_cand}")


def validate_case(case, command: str, context: str) -> None:
    check(isinstance(case, dict), f"{context}: expected object, got {case!r}")
    check_str(case.get("name"), f"{context}.name")
    check_in(case.get("mode"), ("subprocess", "inprocess"), f"{context}.mode")
    status = case.get("status")
    check_in(status, ("ok", "error"), f"{context}.status")
    check_eq(case.get("metric"), "time_ns", f"{context}.metric")
    check_int(case.get("warmup"), f"{context}.warmup", minimum=0)
    repetitions = case.get("repetitions")
    check_int(repetitions, f"{context}.repetitions", minimum=1)

    samples = case.get("samples")
    check(isinstance(samples, list), f"{context}.samples: expected array, got {samples!r}")

    summary = case.get("summary")
    error = case.get("error")
    decision = case.get("decision")
    comparison = case.get("comparison")

    if status == "ok":
        check_eq(len(samples), repetitions, f"{context}.samples length (should equal repetitions)")
        for i, sample in enumerate(samples):
            check_number(sample, f"{context}.samples[{i}]")
            check(sample >= 0, f"{context}.samples[{i}]: expected >= 0, got {sample!r}")
        check(isinstance(summary, dict), f"{context}.summary: expected object for status ok, got {summary!r}")
        validate_summary(summary, f"{context}.summary")
        check_eq(summary["n"], repetitions, f"{context}.summary.n")
        check_eq(summary["min"], min(samples), f"{context}.summary.min")
        check_eq(summary["max"], max(samples), f"{context}.summary.max")
        check(error is None, f"{context}.error: expected null for status ok, got {error!r}")
        if command == "compare":
            validate_comparison(case, context)
        else:
            check(decision is None, f"{context}.decision: expected null for {command}, got {decision!r}")
            check(comparison is None, f"{context}.comparison: expected null for {command}, got {comparison!r}")
    else:
        check_eq(samples, [], f"{context}.samples for a failed case")
        check(summary is None, f"{context}.summary: expected null for status error, got {summary!r}")
        check(isinstance(error, dict), f"{context}.error: expected object for status error, got {error!r}")
        code = error.get("code")
        check_in(code, ERROR_CODES, f"{context}.error.code")
        check_str(error.get("message"), f"{context}.error.message")
        check(decision is None, f"{context}.decision: expected null for a failed case, got {decision!r}")
        check(comparison is None, f"{context}.comparison: expected null for a failed case, got {comparison!r}")


def validate_report(report, command: str, context: str = "report") -> None:
    """Validate the full JSON report contract from docs/SPEC.md section 8."""
    check(isinstance(report, dict), f"{context}: expected top-level object, got {type(report).__name__}")

    check_eq(report.get("schema_version"), 1, f"{context}.schema_version")
    check_eq(report.get("tool"), "benchlab", f"{context}.tool")
    check_eq(report.get("command"), command, f"{context}.command")

    tool_version = report.get("tool_version")
    check_str(tool_version, f"{context}.tool_version")
    check(SEMVER_RE.match(tool_version) is not None,
          f"{context}.tool_version: expected a semantic version like 0.1.0, got {tool_version!r}")

    generated_at = report.get("generated_at")
    check(isinstance(generated_at, str) and ISO_UTC_RE.match(generated_at) is not None,
          f"{context}.generated_at: expected ISO-8601 UTC timestamp ending in Z, got {generated_at!r}")

    exit_code = report.get("exit_code")
    check_int(exit_code, f"{context}.exit_code")

    metadata = report.get("metadata")
    validate_metadata(metadata, context)
    check_eq(metadata["benchlab_version"], tool_version, f"{context}.metadata.benchlab_version")

    cases = report.get("cases")
    check(isinstance(cases, list) and cases, f"{context}.cases: expected non-empty array, got {cases!r}")
    names = []
    for i, case in enumerate(cases):
        validate_case(case, command, f"{context}.cases[{i}]")
        names.append(case["name"])
    check_eq(len(set(names)), len(names), f"{context}.cases: duplicate case names {names!r}")

    ok_cases = [c for c in cases if c["status"] == "ok"]
    failed_cases = [c for c in cases if c["status"] == "error"]
    verdicts = [c["decision"]["verdict"] for c in ok_cases if isinstance(c.get("decision"), dict)]
    counts = {verdict: verdicts.count(verdict) for verdict in DECISION_VERDICTS}

    summary = report.get("summary")
    check(isinstance(summary, dict), f"{context}.summary: expected object, got {summary!r}")
    expected_summary = {
        "cases_total": len(cases),
        "cases_ok": len(ok_cases),
        "cases_failed": len(failed_cases),
        "regressions": counts["regression"],
        "improvements": counts["improvement"],
        "no_change": counts["no_change"],
        "noise": counts["noise"],
    }
    for key, expected in expected_summary.items():
        check_int(summary.get(key), f"{context}.summary.{key}")
        check_eq(summary[key], expected, f"{context}.summary.{key}")

    if command == "compare":
        decision = report.get("decision")
        check(isinstance(decision, dict), f"{context}.decision: expected object for compare, got {decision!r}")
        check_in(decision.get("verdict"), OVERALL_VERDICTS, f"{context}.decision.verdict")
        check_eq(decision.get("rule"), "practical_and_statistical", f"{context}.decision.rule")
        check_number(decision.get("min_effect"), f"{context}.decision.min_effect")
        check_number(decision.get("alpha"), f"{context}.decision.alpha")
        regressions = [c["name"] for c in ok_cases
                       if isinstance(c.get("decision"), dict) and c["decision"]["verdict"] == "regression"]
        improvements = [c["name"] for c in ok_cases
                        if isinstance(c.get("decision"), dict) and c["decision"]["verdict"] == "improvement"]
        check_eq(decision.get("regressions"), regressions, f"{context}.decision.regressions")
        check_eq(decision.get("improvements"), improvements, f"{context}.decision.improvements")
        check_str(decision.get("reason"), f"{context}.decision.reason")

        if failed_cases:
            expected_verdict, expected_exit = "error", 3
        elif regressions:
            expected_verdict, expected_exit = "regression", 1
        else:
            expected_verdict, expected_exit = "no_regression", 0
        check_eq(decision["verdict"], expected_verdict, f"{context}.decision.verdict")
        check_eq(exit_code, expected_exit, f"{context}.exit_code")

        baseline = report.get("baseline")
        check(isinstance(baseline, dict), f"{context}.baseline: expected object for compare, got {baseline!r}")
        check_str(baseline.get("path"), f"{context}.baseline.path")
        recorded_at = baseline.get("recorded_at")
        check(recorded_at is None or (isinstance(recorded_at, str) and ISO_UTC_RE.match(recorded_at) is not None),
              f"{context}.baseline.recorded_at: expected ISO-8601 UTC string or null, got {recorded_at!r}")
    else:
        check(report.get("decision") is None, f"{context}.decision: expected null for {command}, got {report.get('decision')!r}")
        check(report.get("baseline") is None, f"{context}.baseline: expected null for {command}, got {report.get('baseline')!r}")
        expected_exit = 3 if failed_cases else 0
        check_eq(exit_code, expected_exit, f"{context}.exit_code")


def validate_baseline(baseline, context: str = "baseline") -> None:
    """Validate a baseline written by `record` against docs/SPEC.md section 6.1."""
    check(isinstance(baseline, dict), f"{context}: expected top-level object, got {type(baseline).__name__}")
    check_eq(baseline.get("schema_version"), 1, f"{context}.schema_version")
    check_eq(baseline.get("kind"), "baseline", f"{context}.kind")
    check_eq(baseline.get("tool"), "benchlab", f"{context}.tool")
    tool_version = baseline.get("tool_version")
    check_str(tool_version, f"{context}.tool_version")
    check(SEMVER_RE.match(tool_version) is not None,
          f"{context}.tool_version: expected a semantic version, got {tool_version!r}")
    recorded_at = baseline.get("recorded_at")
    check(isinstance(recorded_at, str) and ISO_UTC_RE.match(recorded_at) is not None,
          f"{context}.recorded_at: expected ISO-8601 UTC timestamp ending in Z, got {recorded_at!r}")
    metadata = baseline.get("metadata")
    validate_metadata(metadata, context)
    check_eq(metadata["benchlab_version"], tool_version, f"{context}.metadata.benchlab_version")

    cases = baseline.get("cases")
    check(isinstance(cases, list) and cases, f"{context}.cases: expected non-empty array, got {cases!r}")
    names = []
    for i, case in enumerate(cases):
        cctx = f"{context}.cases[{i}]"
        check(isinstance(case, dict), f"{cctx}: expected object, got {case!r}")
        check_str(case.get("name"), f"{cctx}.name")
        names.append(case["name"])
        check_in(case.get("mode"), ("subprocess", "inprocess"), f"{cctx}.mode")
        check_eq(case.get("metric"), "time_ns", f"{cctx}.metric")
        samples = case.get("samples")
        check(isinstance(samples, list) and samples, f"{cctx}.samples: expected non-empty array, got {samples!r}")
        for j, sample in enumerate(samples):
            check_number(sample, f"{cctx}.samples[{j}]")
            check(sample >= 0, f"{cctx}.samples[{j}]: expected >= 0, got {sample!r}")
        summary = case.get("summary")
        check(isinstance(summary, dict), f"{cctx}.summary: expected object, got {summary!r}")
        validate_summary(summary, f"{cctx}.summary")
        check_eq(summary["n"], len(samples), f"{cctx}.summary.n")
    check_eq(len(set(names)), len(names), f"{context}.cases: duplicate case names {names!r}")


# ---------------------------------------------------------------------------
# Markdown report helpers (docs/SPEC.md section 8.6)
# ---------------------------------------------------------------------------

def md_first_line(text: str) -> str:
    for line in text.splitlines():
        if line.strip():
            return line.strip()
    return ""


def md_sections(text: str) -> dict[str, str]:
    sections: dict[str, list[str]] = {}
    current = None
    for line in text.splitlines():
        stripped = line.strip()
        if stripped.startswith("## "):
            current = stripped
            sections.setdefault(current, [])
        elif current is not None:
            sections[current].append(line)
    return {heading: "\n".join(body) for heading, body in sections.items()}


def md_table_rows(section_text: str) -> list[str]:
    return [line.strip() for line in section_text.splitlines() if line.strip().startswith("|")]


def md_cells(row: str) -> list[str]:
    return [cell.strip() for cell in row.strip().strip("|").split("|")]


def check_md_table(section_text: str, headers, what: str) -> list[str]:
    rows = md_table_rows(section_text)
    check(len(rows) >= 3, f"{what}: expected a Markdown table with header, separator and data rows, got {rows!r}")
    header_cells = [cell.casefold() for cell in md_cells(rows[0])]
    for header in headers:
        wanted = header.casefold()
        found = any(
            cell == wanted or cell.startswith(wanted + " ") or cell.startswith(wanted + " (")
            for cell in header_cells
        )
        check(found, f"{what}: table header missing column {header!r}; header cells: {header_cells!r}")
    check("ns" in rows[0].casefold(), f"{what}: table header should state the unit 'ns', got {rows[0]!r}")
    separator = rows[1]
    check(re.fullmatch(r"\|?[\s:|-]+\|?", separator) is not None and "-" in separator,
          f"{what}: table separator row is malformed: {separator!r}")
    return rows[2:]


def check_md_row(rows: list[str], case_name: str, required_tokens, what: str) -> str:
    matches = [row for row in rows if case_name in [cell.strip() for cell in md_cells(row)]]
    check(len(matches) == 1, f"{what}: expected exactly one data row for case {case_name!r}, got {matches!r}")
    row = matches[0]
    for token in required_tokens:
        check_contains(row, token, f"{what}: row for {case_name!r}", casefold=True)
    return row


def check_md_metadata(metadata_text: str, *, config_path: str, seed: int,
                      baseline_path: str | None = None) -> None:
    lowered = metadata_text.casefold()
    for label in METADATA_LABELS:
        check_contains(lowered, label, "markdown metadata labels")
    check_contains(metadata_text, config_path, "markdown metadata config path")
    check_contains(metadata_text, str(seed), "markdown metadata seed")
    if baseline_path is not None:
        for label in COMPARE_METADATA_LABELS:
            check_contains(lowered, label, "markdown compare metadata labels")
        check_contains(metadata_text, baseline_path, "markdown metadata baseline path")


# ---------------------------------------------------------------------------
# Convenience wrappers for common expectations
# ---------------------------------------------------------------------------

def run_and_report(ctx: Ctx, args, *, report_name: str = "report.json", md_name: str | None = None,
                   expected_exit: int, env=None, cwd=None, timeout: float = 30.0,
                   what: str = "benchlab") -> tuple[Result, dict, Path, Path | None]:
    report_path = ctx.tmp_path(report_name)
    md_path = ctx.tmp_path(md_name) if md_name else None
    full_args = list(args) + ["--report-json", str(report_path)]
    if md_path is not None:
        full_args += ["--report-md", str(md_path)]
    result = ctx.run(full_args, env=env, cwd=cwd, timeout=timeout)
    expect_exit(result, expected_exit, what)
    check(report_path.is_file(), f"{what}: expected JSON report at {report_path}")
    report = load_json_strict(report_path)
    if md_path is not None:
        check(md_path.is_file(), f"{what}: expected Markdown report at {md_path}")
    return result, report, report_path, md_path
