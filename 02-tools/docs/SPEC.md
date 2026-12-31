# `benchlab` — Level 2 specification

**Status:** normative contract for the module 02 capstone (`benchlab`: benchmark runner +
statistical regression detector). This file, the acceptance tests in [`../tests/`](../tests/)
and the assignment sheet [`assignment.pdf`](assignment.pdf) are the task. Where this file
and the assignment sheet overlap, the assignment sheet states *what* you must build and this
file states the *interface* it must expose.

**What is fixed.** The command line, exit codes, config file schema, metric acquisition and
failure semantics, baseline file schema, decision-rule semantics, JSON report schema, required
Markdown report content, run metadata, and the diagnostic/error format.

**What is yours.** Architecture, module boundaries, headers, the JSON parser (line/column
tracking included), data structures, the statistical test choice and its implementation, the
in-process callable registry API, the fuzz target, unit tests, CI, and the README comparison.
No implementation skeleton is provided; the stub in `src/main.cpp` only proves the target
builds.

**Normative language.** *Must* is checked by the acceptance suite (or is a hard contract).
*Should* is a strong recommendation. *May* is optional. Acceptance tests are black-box: they
run the `benchlab` executable and inspect stdout, stderr, exit status and files. They never
link against your code, so your internal API is entirely your choice. Do not edit the
acceptance tests or fixtures to make them pass; the acceptance suite is the judge.

The acceptance suite deliberately does **not** check statistical accuracy (hand-computed
medians, bootstrap values, p-values), the planted 10 %/1 % demonstration, the parser fuzz
target, golden report tests, sanitizers, clang-tidy or CI. Those are required by the
assignment sheet and are yours to test. See §13.

---

## 1. Conventions

- **Time and units.** Every measurement is a duration in **nanoseconds (ns)**, stored in JSON
  as a finite number (integer or floating-point). Reports always use the metric name
  `"time_ns"`, regardless of how the sample was obtained. Convert at acquisition:
  `1 us = 1000 ns`, `1 ms = 1 000 000 ns`, `1 s = 1 000 000 000 ns`. Implementations may store
  samples as integers or floating-point numbers; the acceptance fixtures only use values that
  are integral in ns, so integer-nanosecond storage is fine.
- **JSON.** UTF-8, RFC 8259, no comments, no trailing commas, no `NaN`/`Infinity` tokens.
  Report and baseline numbers must be finite. Consumers must ignore unknown extra fields;
  you may add fields beyond the required ones.
- **Paths.** In diagnostics and reports, the config and baseline paths are the strings **as
  given on the command line** (do not rewrite them to absolute paths). `cwd` inside a config is
  resolved as described in §4.5.
- **Determinism.** Given the same config, baseline, child behaviour and `seed`, the decision,
  the summaries and the exit code must be identical. Wall-clock samples are of course not
  identical across runs; the acceptance tests avoid any decision that depends on wall-clock
  accuracy (see §12).
- **Case order.** Cases execute sequentially, one at a time, in config order; the report lists
  them in that order. Reports are written after all cases have been attempted.

---

## 2. Command-line interface

### 2.1 Synopsis

```
benchlab <command> [options]

Commands:
  run       run the cases in a config and print/report measurements (no comparison)
  record    run the cases and store the measurements as a baseline
  compare   run the cases and compare them against a stored baseline
  help      show help (same as --help; `help <command>` is the same as `<command> --help`)

Global:
  benchlab --help | -h
  benchlab --version
```

`benchlab` with no arguments is a usage error (exit 2), not help. Its diagnostic must contain the
word `usage` (a usage line naming `benchlab`).

### 2.2 Options

Options are given as `--option VALUE` (a separate argument). Supporting `--option=VALUE` is
optional. Options may appear in any order after the subcommand. Options valid for only some
commands are **usage errors** for the other commands.

| Option | Commands | Meaning |
|---|---|---|
| `--config PATH` | `run`, `record`, `compare` | **Required.** Config file to read (§4). |
| `--baseline PATH` | `record`, `compare` | **Required.** `record`: where to write the baseline. `compare`: baseline to read (§6). |
| `--report-json PATH` | `run`, `record`, `compare` | Write the JSON report (§8) to `PATH`. |
| `--report-md PATH` | `run`, `record`, `compare` | Write the Markdown report (§8) to `PATH`. |
| `--seed N` | `run`, `record`, `compare` | Unsigned 64-bit integer; overrides the config `seed` (default `12345`). |
| `--min-effect FRACTION` | `compare` | Finite number ≥ 0; overrides config `decision.min_effect` (default `0.05`). |
| `--alpha FRACTION` | `compare` | Number with `0 < alpha < 1`; overrides config `decision.alpha` (default `0.05`). |

Rules:

- Unknown commands, unknown options, missing required options, a missing option value, an
  option that is not valid for the command, a positional argument, a duplicate option, and an
  option value that fails the type/range above are **usage errors**: exit 2, stdout empty, a
  diagnostic on stderr that names the offending command, option or argument (see §3). For a bad
  option value the message must name the option (for example `--alpha`), not only the value.
- Precedence for the decision parameters: **CLI option > config `decision` > default**.
  `--seed` overrides config `seed`; the effective seed appears in `metadata.seed`.
- A command may write one or both reports. Reports are written to files only; stdout carries a
  short human summary (§3.2), never JSON.

### 2.3 Help and version

- `benchlab --help`, `benchlab -h` and `benchlab help` print general help to **stdout** and
  exit 0. General help must name the commands `run`, `record`, `compare`, `help` and the
  options `--config`, `--baseline`, `--report-json`, `--report-md`, `--min-effect`, `--alpha`,
  `--seed`.
- `benchlab <command> --help` and `benchlab help <command>` print help for that command to
  stdout and exit 0. Command help must list the options valid for that command (at minimum
  `--config`; plus `--baseline`, `--report-json`, `--report-md`, `--seed`, and for `compare`
  `--min-effect`, `--alpha`).
- `benchlab --version` prints a single line `benchlab <version>` to stdout and exits 0. The
  version comes from the build (`BENCHLAB_VERSION`, currently `0.1.0`) and must equal
  `tool_version` / `metadata.benchlab_version` in reports.
- Help and version write nothing to stderr.

### 2.4 Exit codes

| Code | Meaning |
|---|---|
| `0` | Success. For `compare`: no regression (verdict `no_regression`, i.e. only `no_change`, `noise` or `improvement` cases). |
| `1` | `compare` only: at least one case is a regression (verdict `regression`). |
| `2` | Usage, configuration or input error: bad CLI, unreadable/invalid config, unreadable/invalid/mismatched baseline (including a baseline case whose median is not positive), or an unknown in-process callable. No case is run and **no report is written**. |
| `3` | Runtime failure: at least one case failed (spawn failure, timeout, non-zero child exit, child killed by signal, invalid child output, in-process callable threw), or a report/baseline could not be written. Completed reports are still written. |

Precedence during `compare`: a case failure (3) takes precedence over a regression (1); a
usage/config/input error (2) is decided before any case runs. For `run`/`record` the only
successful code is 0; any failed case gives 3. `record` never writes or modifies the baseline
when any case failed (§6.3).

---

## 3. Streams and diagnostics

### 3.1 stderr and error format

- On success (`run`/`record` exit 0; `compare` exit 0 or 1 with no failed cases), **stderr is
  empty**.
- Diagnostics go to **stderr** only. On a usage/config/input error (exit 2) **stdout is
  empty**, and no report or baseline file is created or overwritten (an existing file at a
  `--report-json`, `--report-md` or `--baseline` path is left untouched).
- Usage/config/input diagnostics use this form:

  ```
  benchlab: error: <message>
  benchlab: error: <path>:<line>:<column>: <message>
  ```

  where `<path>` is the config or baseline path as given, and `<line>`/`<column>` are 1-based
  positions in that file. A config/baseline JSON syntax error has a message of the form
  `invalid JSON: <details>`. A semantic error (unknown/missing field, wrong type, bad value,
  duplicate case name, bad `cwd`, unknown in-process callable, invalid baseline, ...) must
  name the offending field (for nested objects, the innermost key), case name or value, and
  point at the offending value (for an unknown field, at its key) or, for a missing field, at the
  containing object. Columns count bytes.
  - Example: `benchlab: error: tests/fixtures/bad_configs/unknown_case_field.json:12:7: unknown field "turbo"`.
  - Example: `benchlab: error: tests/fixtures/baselines/bad/wrong_kind.json:3:11: "kind" must be "baseline"`.
- A file that cannot be opened/read: `benchlab: error: cannot read <path>: <reason>` (exit 2).
- Each failed case also produces at least one stderr line of the form

  ```
  benchlab: error: case <name>: <error code>: <message>
  ```

  (exit 3). Other diagnostics may accompany it. Failed-case messages may contain multiline
  child output.
- An I/O failure writing a report or baseline gives `benchlab: error: cannot write <path>:
  <reason>` and exit 3.

### 3.2 stdout

- Help and `--version` output goes to stdout with exit 0.
- After every completed command (`run`, `record`, `compare`, including runs that end in exit 1
  or 3), a concise human-readable summary is printed to **stdout**. The exact layout is yours,
  but it must:
  - name **every case** in the run (all cases, including failed ones);
  - for `compare`, contain the overall verdict token exactly: `regression`, `no_regression`
    or `error` (see §7.4); and for each case its decision token (`regression`,
    `improvement`, `no_change`, `noise`) or `error`;
  - for `run`/`record`, show each case name and whether it succeeded or failed (including the
    error code for failed cases).
- On a usage/config/input error (exit 2) stdout is empty.

---

## 4. Config file

The config is a JSON object. A strict parser is required: every unknown field is rejected,
every missing required field is rejected, every wrong type/range is rejected, and every error
carries a file location (§3.1). The parser is fuzzed by you (assignment R6); it must survive
arbitrary bytes without crashing or leaking.

### 4.1 Top-level schema

| Field | Type | Required | Notes |
|---|---|---|---|
| `schema_version` | integer | yes | Must be exactly `1`. |
| `cases` | array of case objects | yes | Non-empty. Case `name`s must be unique within the file. |
| `seed` | unsigned integer (0 … 2^64−1) | no | Resampling seed. Default `12345`. |
| `decision` | object | no | Comparison settings; validated for every command, applied by `compare` only. |

`decision` object:

| Field | Type | Required | Notes |
|---|---|---|---|
| `min_effect` | number | no | Practical-effect threshold as a fraction of the baseline median. Finite, `>= 0`. Default `0.05` (5 %). |
| `alpha` | number | no | Significance level. Finite, `0 < alpha < 1`. Default `0.05`. |

Unknown fields at any level are errors.

### 4.2 Case schema (common fields)

| Field | Type | Required | Notes |
|---|---|---|---|
| `name` | string | yes | Non-empty, no ASCII control characters, unique in the file. Appears in reports and decisions. |
| `mode` | string | yes | `"subprocess"` or `"inprocess"`. |
| `warmup` | integer | yes | Number of unmeasured invocations, `>= 0`. |
| `repetitions` | integer | yes | Number of measured invocations, `>= 1`. |
| `metric` | object | yes | How the metric is obtained (§4.3). |

### 4.3 Metric object

| Field | Type | Required | Notes |
|---|---|---|---|
| `source` | string | yes | `"wall_time"` or `"stdout"`. |
| `unit` | string | when `source == "stdout"` | One of `"ns"`, `"us"`, `"ms"`, `"s"`. Forbidden when `source == "wall_time"`. |

- `"wall_time"`: the sample is the wall-clock duration of one child-process invocation,
  measured by `benchlab` from immediately before starting the child until after it has been
  reaped (it includes process start-up and teardown). Valid for both modes; an in-process
  sample is the wall-clock duration of one callable invocation.
- `"stdout"`: subprocess only. The sample is a number printed by the child, converted to ns
  using `unit` (§5.3).

### 4.4 Mode-specific fields

**`"subprocess"` cases** additionally require and allow:

| Field | Type | Required | Notes |
|---|---|---|---|
| `command` | array of strings | yes | Non-empty; every element non-empty and free of NUL. Executed directly (no shell), `argv[0]` resolved via `PATH` in the child's environment (§5.2). |
| `timeout_ms` | integer | yes | `>= 1`. Per-invocation timeout in milliseconds (§5.4). |
| `cwd` | string | no | Working directory for the child. Relative paths are resolved against the **directory containing the config file** (absolute paths are used as is). It must exist and be a directory; otherwise it is a config error with location. Default: `benchlab`'s own working directory. |
| `env` | object (string → string) | no | Extra environment variables overlaid on the inherited environment (§5.2). Keys non-empty, no `=` or NUL; values contain no NUL. |

`"subprocess"` cases must not contain `callable`.

**`"inprocess"` cases** additionally require and allow only:

| Field | Type | Required | Notes |
|---|---|---|---|
| `callable` | string | yes | Non-empty; name of a callable registered in the `benchlab` binary (§5.6). |

`"inprocess"` cases must not contain `command`, `cwd`, `env` or `timeout_ms`, and their
`metric.source` must be `"wall_time"` (an `"stdout"` metric is a config error, and the message
must mention the offending value `stdout`). An unknown callable is a config error (exit 2)
reported at the `callable` value, and the message must name the unknown callable. Callable names
are looked up only after the whole file has passed every other check, so a config with both a
schema error and an unregistered name reports the schema error.

### 4.5 Config `cwd` and command resolution

- `benchlab` loads and validates the whole config before running any case.
- If the config path is relative, it is resolved against `benchlab`'s working directory for
  the purpose of locating `cwd` (the error/report text still uses the path as given).
- `command` is executed directly (`execvp`-style), never through a shell. Arguments containing
  spaces, `;`, `$`, quotes or `=` are passed verbatim; no expansion or word splitting occurs.
- The child inherits `benchlab`'s environment, with `env` entries added/overriding. `cwd`, if
  present, is the child's working directory.

### 4.6 Example

```json
{
  "schema_version": 1,
  "seed": 12345,
  "decision": {"min_effect": 0.05, "alpha": 0.05},
  "cases": [
    {
      "name": "parse_small",
      "mode": "subprocess",
      "warmup": 2,
      "repetitions": 10,
      "metric": {"source": "wall_time"},
      "command": ["build/bench_parse", "--case", "small"],
      "cwd": "../workloads",
      "timeout_ms": 5000
    },
    {
      "name": "sha256_1mb",
      "mode": "inprocess",
      "callable": "sha256_1mb",
      "warmup": 1,
      "repetitions": 20,
      "metric": {"source": "wall_time"}
    }
  ]
}
```

Fixtures under `tests/fixtures/configs/` and `tests/fixtures/bad_configs/` are worked examples
of valid configurations and of each rejection class.

---

## 5. Execution model

### 5.1 Case lifecycle

For each case, in config order:

1. Perform `warmup` invocations. They are **not** recorded.
2. Perform `repetitions` measured invocations; each successful invocation appends one sample
   (in ns) to `samples`, in run order.
3. Stop the case at the first failed invocation (warmup or measured). A failed case has
   `samples: []`, `status: "error"`, `summary: null`, and an `error` object (§5.5).
4. Continue with the next case even if a case failed. A failed case never contributes data to
   statistics or decisions.

`run`/`record` then finish (exit 0 if no case failed, else 3). `compare` additionally compares
each successful case against its baseline (§7).

### 5.2 Subprocess invocation

- Start the child from `command` with the resolved `cwd` and environment; capture stdout and
  stderr **separately**. Both pipes must be drained while the child runs, so a child that
  writes more than a pipe buffer to either stream cannot deadlock the runner (it may write
  hundreds of KiB; the runner must handle it).
- `timeout_ms` applies to **each invocation** independently: if the child is still running
  after `timeout_ms`, terminate it, reap it, and fail the case with `timeout`. The runner must
  not wait for the child's natural completion after the timeout, and must not leave the child
  process running.
- When the child exits on its own:
  - exit status 0 and valid metric → success;
  - non-zero exit status → failure `child_exit`; the report message must include the numeric
    exit status and the child's stderr (truncated to at most 4096 bytes);
  - terminated by a signal → failure `child_signal`; the report message must include the
    signal number and the child's stderr (truncated);
  - couldn't start (e.g. executable not found, bad `cwd` at spawn time, exec error) → failure
    `spawn_failed`; the message must include the command name/reason.
- Child stdout is only interpreted for `source: "stdout"`; for `wall_time` it is drained and
  discarded on success (and not part of the sample). Child stderr on success is drained and
  discarded; on failure it feeds the diagnostic message.
- "Never mix tool diagnostics into the measured output": the sample is either the measured
  wall time or the parsed number, never a statistic the child printed on the side.

### 5.3 `stdout` metric format

For a successful invocation the child's stdout must consist of exactly one decimal number,
optionally surrounded by whitespace (spaces, tabs, `\r`, `\n`), and nothing else:

```
[whitespace] [+|-] digits [ . digits ] [ (e|E) [+|-] digits ] [whitespace]
```

- The value, after the optional sign and exponent, must be finite and `>= 0`.
- Anything else is a failure `invalid_output` (not a measurement, not a config error): extra
  text, a second number, `nan`/`inf`, a negative value, an empty stdout, or an unparseable
  token. The error message must include a short snippet of the offending stdout (at most 128
  characters).
- The value is converted to ns using `unit` (§1).
- Stderr from the child does not affect parsing (it is still captured separately).

### 5.4 Timeouts

`timeout_ms` is per invocation (see §5.2). A timeout during warmup or measurement fails the
case with code `timeout`; the message must include the timeout duration in milliseconds. No
sample from the timed-out invocation is recorded.

### 5.5 Failure error codes

| `error.code` | Trigger |
|---|---|
| `spawn_failed` | Child process could not be started. |
| `timeout` | Child still running after `timeout_ms`. |
| `child_exit` | Child exited with non-zero status. |
| `child_signal` | Child was terminated by a signal. |
| `invalid_output` | `stdout` metric could not be parsed as one finite non-negative number. |
| `callable_threw` | In-process callable threw an exception. |

`error` is `{"code": <string>, "message": <non-empty string>}`. Extra keys are allowed. The
message must be useful on its own: include what happened and the diagnostic detail required
above (exit status/signal/timeout, child stderr snippet, offending stdout snippet, exception
`what()`). In-process failures (`callable_threw`) stop that case and are reported like any
other failed case.

### 5.6 In-process mode

The *registration mechanism* is yours to design (e.g. a registry populated by a macro or a
table of `{name, callable}` entries); the acceptance suite does not prescribe it. The
following properties are required, and your README must document them:

- Cases are `mode: "inprocess"` and refer to a callable by `callable` name; running such a case
  does not spawn a process.
- Each sample is the wall-clock duration of one callable invocation in ns; warmup and
  `repetitions` have the same meaning and order as subprocess mode.
- **Isolation.** Cases must not silently prime one another. The tool must give each case a
  fresh per-case context or reset any benchmark state it owns before warmup, and must not
  reuse one case's warmup/measurement state for another case. Process-global/static state inside
  a callable is outside the runner's control: document what is guaranteed and what is not.
- **Timeouts are not enforced in-process** (a callable cannot be safely pre-empted). A hanging
  callable hangs `benchlab`; state this limitation. `timeout_ms` is a config error on in-process
  cases.
- A throwing callable fails the case with `callable_threw`; do not let exceptions escape the
  runner or abort the remaining cases.
- An unknown callable is a config error: exit 2, stdout empty, location at the `callable`
  value, message naming the callable. All names are resolved before any case runs.
- The binary must register at least one demo in-process workload, and your own tests must
  exercise in-process mode, isolation, warmup/repetitions and the throwing-callable path.

---

## 6. Baseline file

### 6.1 What `record` writes

`record` writes a JSON object:

| Field | Type | Required when written | Notes |
|---|---|---|---|
| `schema_version` | integer | yes | `1`. |
| `kind` | string | yes | `"baseline"`. |
| `tool` | string | yes | `"benchlab"`. |
| `tool_version` | string | yes | Same as `--version`. |
| `recorded_at` | string | yes | ISO-8601 UTC timestamp ending in `Z`. |
| `metadata` | object | yes | Same shape as report metadata (§8.1): `benchlab_version`, `build`, `host`, `command_line`, `config_path`, `seed`. |
| `cases` | array | yes | One entry per successful case, in config order. |

Each baseline case object:

| Field | Type | Required when written | Notes |
|---|---|---|---|
| `name` | string | yes | Case name. |
| `mode` | string | yes | `"subprocess"` or `"inprocess"`. |
| `metric` | string | yes | `"time_ns"`. |
| `samples` | array of numbers | yes | Raw samples in ns, in run order, length `repetitions`. |
| `summary` | object | yes | Same shape as report case summary (§8.3). |

The raw samples are the source of truth for comparisons; `summary` is informational. A
baseline written by `record` must contain `schema_version`, `kind`, `cases`, `samples` for
every case, and must be accepted by `compare`'s structural checks (see §6.3 on zero medians).

### 6.2 What `compare` requires when reading

`compare` accepts baselines produced by `record` and hand-written fixtures. Reading is strict
on the required structure and lenient on optional descriptive fields:

- The file must be valid JSON and a top-level object.
- `schema_version` must be the integer `1`; `kind` must be `"baseline"`.
- `cases` must be a non-empty array of objects with unique non-empty `name`s.
- Each case must have `samples`: a non-empty array of finite numbers `>= 0`.
- For every case in the **config**, a baseline case with the same `name` must exist. Extra
  baseline cases are ignored. A missing baseline case is an input error (exit 2); the message
  must name the case and the baseline path.
- For every matched case, the baseline **median must be strictly positive** (relative effect
  divides by it). A zero (or non-positive) baseline median is an input error (exit 2) reported
  at that case's `samples` value; the message names the case and says the median must be
  positive.
- Structural/semantic baseline errors carry a location (`<path>:<line>:<column>: ...`) and a
  message naming the offending field. An error inside a case object also names that case (a
  bad or missing `samples` names both `samples` and the case; a duplicate names the repeated
  name). A missing case may carry no location but must name the baseline path and the case.
- All baseline validation (including the missing-case and positive-median checks) happens
  **before any case runs**, and no report is written for exit 2.

### 6.3 `record` safety

- If every case succeeds, the baseline file is written (replacing any existing file).
- If **any** case fails, `record` exits 3, does not create the baseline, and does not modify an
  existing baseline file. A requested report is still written, with the failure recorded.
- `record` does not read or validate an existing baseline.
- `record` stores what was measured, zeros included (§5.3 allows them). A case whose median is
  zero gives a well-formed baseline that `compare` rejects with exit 2 (§6.2: a relative effect
  against zero is undefined). The `record` summary on stdout should point this out.

---

## 7. Statistics, comparison and the decision rule

### 7.1 Per-case summary (all successful cases)

For `samples` sorted ascending as `x[0..n-1]`:

- **median**: `x[n/2]` if `n` is odd; `(x[n/2 - 1] + x[n/2]) / 2` if `n` is even.
- **MAD**: unscaled median absolute deviation: `median(|x[i] - median|)` (no 1.4826 factor).
- **IQR**: `Q(0.75) - Q(0.25)`, where `Q(p)` uses linear interpolation between order
  statistics at position `p*(n-1)` (the R type-7 / NumPy default definition):
  `h = p*(n-1)`, `lo = floor(h)`, `Q = x[lo] + (h - lo) * (x[lo+1] - x[lo])` (for `lo+1 == n`
  use `x[lo]`). For `n == 1`, `IQR = 0`.
- **min**, **max**: smallest and largest sample.
- **Bootstrap confidence interval**: 95 % percentile bootstrap interval for the **median**.
  `B = 1000` resamples with replacement per case; compute the median of each resample; take the
  2.5 % and 97.5 % quantiles of the 1000 resampled medians (type-7 interpolation as above).
  Resampling must be deterministic given the effective `seed` and the samples; the PRNG
  algorithm is your choice, documented in the README. For `n == 1` the interval is
  `[x[0], x[0]]`. `ci_low <= ci_high` and both are finite.

The summary object is:

```json
{"n": 8, "median": 1000000.0, "mad": 0.0, "iqr": 0.0, "min": 1000000.0, "max": 1000000.0,
 "ci_low": 1000000.0, "ci_high": 1000000.0}
```

### 7.2 Comparison quantities

For a successful case with baseline samples `b` (count `n_b`) and candidate samples `c` (count
`n_c`):

- `base_median = median(b) > 0`, `cand_median = median(c)`.
- `relative_effect = (cand_median - base_median) / base_median`. Positive means the candidate
  is **slower** (a regression direction); negative means faster.
- `absolute_effect_ns = cand_median - base_median` (ns).
- **Effect size — Cliff's delta** (required, fixed definition):
  `delta = (C - D) / (n_b * n_c)` where `C` counts pairs `(i, j)` with `c[j] > b[i]` and `D`
  counts pairs with `c[j] < b[i]`; ties contribute 0. `delta` lies in `[-1, 1]`; positive means
  candidate samples tend to be larger (slower), negative means faster. Report it as
  `{"kind": "cliffs_delta", "value": delta}`.
- **Statistical test.** Choose one appropriate for small samples from an unknown distribution
  and document it in the README: a two-sided **Mann–Whitney U** test (recommended; handle ties)
  or **Welch's t-test** (two-sided). Report the test name in `comparison.test` (e.g.
  `"mann_whitney_u"` or `"welch_t"`) and the two-sided p-value in `comparison.p_value`
  (`0 <= p <= 1`). The test is **not** required to be either of these exact names, but it
  must be a documented two-sided test appropriate for the data.
- **Insufficient samples.** Statistical evidence requires at least **2 samples on each side**.
  If `n_b < 2` or `n_c < 2`, do not claim significance: set `p_value` to exactly `1.0` and
  treat the case as not statistically significant.
- **Statistical evidence:** `p_value < alpha` (strict). With insufficient samples, false.
- **Practical evidence:** `relative_effect >= min_effect` for the regression direction, or
  `relative_effect <= -min_effect` for the improvement direction. The effect must also be
  non-zero with the matching sign: equal medians are never practical evidence, even with
  `min_effect = 0`.

### 7.3 Per-case decision

| Condition | `decision.verdict` |
|---|---|
| `relative_effect > 0`, `>= min_effect` **and** statistical evidence | `regression` |
| `relative_effect < 0`, `<= -min_effect` **and** statistical evidence | `improvement` |
| `relative_effect == 0` or `|relative_effect| < min_effect` (no practical evidence, whatever the p-value) | `no_change` |
| practical evidence but **no** statistical evidence (including `n < 2` on either side, or `p_value >= alpha`) | `noise` |

Only `regression` counts as a regression; `improvement`, `no_change` and `noise` are all
non-regressions. A case is never classified by the p-value alone or by the effect size alone.
Each decision has a non-empty `reason` string stating the practical and statistical evidence
that led to it (include the effect, threshold, p-value/alpha or the reason the test could not
be applied). Failed cases have `decision: null` (they are not classified).

### 7.4 Overall verdict and exit code (`compare`)

| Condition | Top-level `decision.verdict` | Exit |
|---|---|---|
| At least one case failed (`status: "error"`) | `error` | 3 |
| No failed case and at least one `regression` case | `regression` | 1 |
| Otherwise (only `improvement` / `no_change` / `noise`) | `no_regression` | 0 |

`decision.regressions` lists the names of cases whose per-case decision is `regression`, in
config order; `decision.improvements` likewise. `decision.reason` is a non-empty overall
explanation. `summary.regressions`, `summary.improvements`, `summary.no_change` and
`summary.noise` count cases by per-case verdict (0 for failed cases and for `run`/`record`).

### 7.5 Worked examples (deterministic; see §12)

| Baseline median | Candidate median | n (base / cand) | p-value (e.g. Mann–Whitney) | Verdict |
|---|---|---|---|---|
| 1 000 356.5 ns | ~20 000 000 ns | 10 / 8 | ≈ 4.6e-5 | `relative_effect` ≈ +19, `regression`, exit 1 |
| 20 000 356.5 ns | ~1 000 000 ns | 10 / 8 | ≈ 4.6e-5 | `relative_effect` ≈ −0.95, `improvement`, exit 0 |
| ~1 000 000 ns (same band) | ~1 000 000 ns (same band) | 10 / 8 | any | `|relative_effect| < 0.005 < 0.05` → `no_change`, exit 0 |
| 1 000 356.5 ns | ~20 000 000 ns | 10 / 8, `min_effect: 100` | ≈ 4.6e-5 | practical threshold not met → `no_change`, exit 0 |
| 1 000 356.5 ns | 20 000 000 ns | 10 / **1** | forced 1.0 | practical, no statistical evidence → `noise`, exit 0 |

The last row is the "no regression without statistical evidence" rule: a 20× apparent slowdown
from a single sample must **not** be reported as a regression.

---

## 8. Reports

Reports are written only when `--report-json` / `--report-md` is given. They are written for
every completed run (exit 0, 1 or 3); nothing is written for exit 2. Each file must be created
or replaced. The JSON report is the primary machine-readable artifact; the Markdown report is
the human-readable one. Both must be consistent with each other and with the exit code.

### 8.1 JSON report — top level

| Field | Type | Notes |
|---|---|---|
| `schema_version` | integer | `1`. |
| `tool` | string | `"benchlab"`. |
| `tool_version` | string | Build version (`BENCHLAB_VERSION`). |
| `command` | string | `"run"`, `"record"` or `"compare"`. |
| `generated_at` | string | ISO-8601 UTC timestamp ending in `Z`, e.g. `2026-12-30T18:30:00Z`. |
| `exit_code` | integer | The process exit code for this run (`0`, `1`, or `3`). |
| `metadata` | object | §8.2. |
| `baseline` | object or null | `null` for `run`/`record`. For `compare`: `{"path": <baseline path as given>, "recorded_at": <baseline recorded_at or null>}`. |
| `decision` | object or null | `null` for `run`/`record`. For `compare`: §8.5. |
| `summary` | object | Counts: `cases_total`, `cases_ok`, `cases_failed`, `regressions`, `improvements`, `no_change`, `noise` (integers). Decision counters are 0 for `run`/`record`; `cases_ok + cases_failed == cases_total`. |
| `cases` | array | One object per config case, in config order (§8.3). |

### 8.2 `metadata` object

| Field | Type | Notes |
|---|---|---|
| `benchlab_version` | string | Equal to `tool_version`. |
| `build` | object | `{"type": <non-empty string>, "compiler": <non-empty string>}`. Use the CMake-provided `BENCHLAB_BUILD_TYPE` (or `"unknown"`) and `BENCHLAB_COMPILER` (or `"unknown"`). |
| `host` | object | `{"os": <non-empty string>, "arch": <non-empty string>, "cpu_count": <integer >= 1>}`. `BENCHLAB_HOST_OS`, `BENCHLAB_HOST_ARCH` and `std::thread::hardware_concurrency()` are provided/available. |
| `command_line` | array of strings | The argument vector as invoked, including `argv[0]`. |
| `config_path` | string | Config path as given on the command line. |
| `seed` | integer | Effective seed (CLI `--seed` > config `seed` > `12345`). |

### 8.3 JSON report — case object

| Field | Type | Notes |
|---|---|---|
| `name` | string | Case name. |
| `mode` | string | `"subprocess"` or `"inprocess"`. |
| `status` | string | `"ok"` or `"error"`. |
| `metric` | string | `"time_ns"`. |
| `warmup` | integer | Configured warmup count. |
| `repetitions` | integer | Configured measured count. |
| `samples` | array of numbers | ns, in run order. `status: "ok"` → length `repetitions`; `status: "error"` → `[]`. |
| `summary` | object or null | §7.1 for `status: "ok"`; `null` for `"error"`. |
| `error` | object or null | §5.5 for `"error"`; `null` for `"ok"`. |
| `decision` | object or null | `run`/`record` or failed case: `null`. `compare` + `"ok"`: `{"verdict": <"regression"|"improvement"|"no_change"|"noise">, "reason": <non-empty string>}`. |
| `comparison` | object or null | `run`/`record` or failed case: `null`. `compare` + `"ok"`: §8.4. |

### 8.4 JSON report — `comparison` object (compare, successful case)

| Field | Type | Notes |
|---|---|---|
| `baseline` | object | Summary of the baseline samples: `n`, `median`, `mad`, `iqr`, `ci_low`, `ci_high` (same definitions as §7.1; recompute from raw baseline samples if the baseline has no stored summary). |
| `relative_effect` | number | §7.2. |
| `absolute_effect_ns` | number | §7.2. |
| `effect_size` | object | `{"kind": "cliffs_delta", "value": <number in [-1, 1]>}`. |
| `test` | string | Non-empty name of the statistical test used. |
| `p_value` | number | In `[0, 1]`; exactly `1.0` when `n_b < 2` or `n_c < 2`. |
| `alpha` | number | Effective alpha. |
| `min_effect` | number | Effective `min_effect`. |

`comparison.relative_effect` must be consistent with the reported medians:
`(candidate summary.median - comparison.baseline.median) / comparison.baseline.median`, and
`comparison.baseline.median > 0`.

### 8.5 JSON report — `decision` object (compare only)

| Field | Type | Notes |
|---|---|---|
| `verdict` | string | `"regression"`, `"no_regression"` or `"error"` (§7.4). |
| `rule` | string | `"practical_and_statistical"`. |
| `min_effect` | number | Effective threshold. |
| `alpha` | number | Effective alpha. |
| `regressions` | array of strings | Names of regression cases, config order. |
| `improvements` | array of strings | Names of improvement cases, config order. |
| `reason` | string | Non-empty overall explanation. |

### 8.6 Markdown report — required content

A Markdown report must contain the following (extra content is welcome). The acceptance tests
locate sections by the exact `##` headings below.

1. First non-empty line: `# benchlab <command> report` (e.g. `# benchlab compare report`).
2. A `## Run metadata` section containing labels (case-insensitive) and values for:
   `Tool version`, `Generated at`, `Command`, `Config`, `Seed`, `Build`; for `compare` also
   `Baseline`, `Min effect`, `Alpha`. The values include the version string, the
   `generated_at` timestamp, the config path, the seed, and (for compare) the baseline path.
3. For `compare`: a `## Decision` section containing the overall verdict token exactly
   (`regression`, `no_regression` or `error`) and the reason (a `Reason:` line or equivalent).
   For `run`/`record` the section is optional.
4. A `## Results` section with a Markdown table (a header row, a `|---|` separator row, and one
   data row per case, in config order). Header cells must include, case-insensitively:
   `Case`, `Mode`, `N`, `Median`, `MAD`, `IQR`, `CI low`, `CI high`, `Status`; for `compare`
   also `Effect`, `p-value`, `Decision`. State the unit `ns` in the numeric headers (e.g.
   `Median (ns)`). Each listed word must start its own header cell, and anything after it must be
   separated by a space (`Median (ns)`, not `Median(ns)`).
   - Successful rows: name, mode, sample count, summary values, status `ok`; for compare also
     the effect (e.g. relative change or delta), p-value, and decision token.
   - Failed rows: name, mode, status containing `error` **and** the error code (e.g.
     `error: timeout`); numeric/statistics cells may show `n/a`, `–` or be empty.
   - The row for a case must contain that case's name and, for compare, its decision token (or
     `error`). The report must not lose failed cases.
5. Raw samples are retained in the JSON report and the baseline; the Markdown report may omit
   them.

### 8.7 Writing and failures

If `--report-json`/`--report-md` is given, the file is written even when the run ends in exit 1
(regression) or exit 3 (case failure), and the report's `exit_code` matches. If writing fails,
print `benchlab: error: cannot write <path>: <reason>` to stderr and exit 3.

---

## 9. Worked end-to-end flow (deterministic fixture scenario)

1. `benchlab record --config tests/fixtures/configs/compare_no_change.json --baseline /tmp/base.json`
   runs `tests/fixtures/workloads/emit_band.py 1000000` for one warmup plus eight measured
   invocations; the eight samples are in `[1 000 000, 1 004 999]` ns and a baseline is written.
2. `benchlab compare --config tests/fixtures/configs/compare_regression.json --baseline /tmp/base.json
   --report-json /tmp/reg.json` runs `emit_band.py 20000000` (one warmup plus eight measured
   invocations); the candidate median is at least ~19× the baseline median, the samples are
   completely separated, the p-value is below 0.05, so the case is `regression`, the verdict
   is `regression`, and the exit code is 1.
3. `benchlab compare --config tests/fixtures/configs/compare_no_change.json --baseline /tmp/base.json
   --report-json /tmp/same.json` runs the same 1 ms band again; both medians are within 0.5 %
   of each other, below the 5 % threshold, so the case is `no_change`, the verdict is
   `no_regression`, and the exit code is 0.

This is the "gate CI" loop: record on `main`, compare on the candidate; a real regression
fails the build with exit 1, noise or an improvement does not.

---

## 10. Metadata provided by the build

The scaffold's `CMakeLists.txt` defines these compile definitions on the `benchlab` target so
the required run metadata is available without extra build plumbing:

| Macro | Value |
|---|---|
| `BENCHLAB_VERSION` | Project version, currently `"0.1.0"`. |
| `BENCHLAB_BUILD_TYPE` | CMake `CMAKE_BUILD_TYPE` (`Debug`, `Release`, …) or `"unknown"`. |
| `BENCHLAB_COMPILER` | `<compiler id> <compiler version>`, e.g. `GNU 16.2.1`. |
| `BENCHLAB_HOST_OS` | CMake `CMAKE_SYSTEM_NAME`, e.g. `Linux`. |
| `BENCHLAB_HOST_ARCH` | CMake `CMAKE_SYSTEM_PROCESSOR`, e.g. `x86_64`. |

Use `std::thread::hardware_concurrency()` (falling back to 1 if it returns 0) for
`host.cpu_count`. You may replace these with richer build identity (e.g. a git commit), as
long as the required fields stay non-empty.

---

## 11. Constraints (from the assignment)

- C++20 and no third-party libraries in the implementation: the standard library, plus the
  POSIX/Linux system interfaces for what it does not cover (processes, pipes, `poll`, signals).
  Catch2 is allowed for your own tests; Google Benchmark only in the README comparison
  experiment.
- No hard-coded knowledge of particular test inputs: the tool must work for any config,
  baseline and workload that follows this specification. Do not special-case fixture names,
  paths, sample values or the acceptance suite.
- The config parser is written by you (or a justified dependency) and fuzzed; it must survive
  arbitrary bytes without crashing or leaking.
- Failures are never data: a failed invocation never contributes a sample, and a failed case
  is never classified as a regression/improvement/noise/no_change.

---

## 12. Acceptance tests: purpose and determinism

The acceptance suite lives in `tests/` (Python 3 standard library only, registered with CTest
as one CTest entry per test; run `python3 tests/run_acceptance.py --list` to see the IDs, and
see `tests/README.md`). It is a black-box contract suite:

- **CLI and usage:** help/version, unknown command/option, missing/invalid/duplicate option
  values, command-specific options.
- **Config validation:** malformed JSON and binary garbage, schema version, unknown/missing
  fields, wrong types/ranges, bad `mode`/`metric`/`cwd`/`env`, duplicate case names, in-process
  field misuse, unknown in-process callable — each with a location-bearing diagnostic and no
  report.
- **Execution:** exact sample capture for the `stdout` metric (ns/us/ms/s conversion), raw
  argv passthrough (no shell), warmup + repetition counts via a counter workload, env overlay,
  wall-clock samples, large child output without deadlock, config-relative `cwd`, run metadata
  and seed.
- **Failure handling:** child non-zero exit, child killed by signal, timeout (enforced
  promptly), unparseable/negative/NaN stdout, spawn failure, continue-after-failure, failed
  case diagnostics, and reports written on exit 3.
- **Baselines and decisions:** static baselines for a clear regression, a clear improvement,
  a within-band no-change, a config threshold that suppresses the regression, a CLI override
  that restores it, an `n < 2` comparison that must not be called a regression, extra baseline
  cases ignored, missing/malformed/zero-median baselines rejected with exit 2, `record`
  success, `record` failure preserving an existing baseline, and a record→compare round trip.
- **Baseline pinning:** exit-code precedence (case failure 3 beats regression 1) and
  per-case/overall verdict consistency. That exit 2 is decided before any case runs is required
  (§2.4, §6.2), but the suite does not look for side effects of a run: test that yourself.

**Why the tests are deterministic.** Decisions are exercised with the `stdout` metric on a
bounded PID-jitter band (see `tests/fixtures/workloads/emit_band.py`), not with wall-clock
thresholds: the baseline and candidate bands are either disjoint by a factor of ~20 or overlap
within 0.5 %, so the verdict does not depend on machine speed or load. The only wall-clock
assertions are (a) every wall-time sample is positive and (b) a 250 ms timeout is enforced long
before the child would finish by itself (within 6 s against a 10 s sleeper in
`run.failure_timeout`; within 30 s against a 60 s sleeper in `compare.failure_precedence`, which
also starts eight other processes). This tests enforcement, not speed. The suite never asserts a specific median for wall-clock data, a specific p-value for
wall-clock data, or the planted 10 %/1 % demonstration — those belong to your own unit tests
and README (§13).

Do not edit the acceptance tests or fixtures. If you believe a test contradicts this
specification, record why in your README/design notes rather than changing the test silently.

---

## 13. Not checked by the acceptance suite — your responsibility

The acceptance tests specify and check the *interface*. The assignment sheet's deliverables
also require, and the acceptance suite does **not** verify:

- **Statistical accuracy:** hand-computed expected values for median, MAD, IQR, bootstrap CI,
  Cliff's delta, the p-value/test, and the decision rule on known inputs; unit tests for each.
- **The planted 10 % / 1 % demonstration:** a real workload showing a planted 10 % regression
  is reliably flagged and a 1 % noise change is not, with the documented rule.
- **Adaptive sample counts / adaptive repetitions.** The provided schema fixes the measured
  count in `repetitions` (per case), and the acceptance suite does not exercise adaptive
  sampling. They are optional. If you implement adaptive repetition counts (see the assignment
  sheet), add them as an optional, documented extension of the config that
  keeps fixed-`repetitions` configs working; do not change the required fields.
- **Seeded, reproducible resampling:** unit tests that the same seed and samples reproduce the
  same CI and that the seed is documented.
- **Parser fuzzing:** a fuzz target exercising the config parser on arbitrary bytes (and a
  sustained run with no crashes/leaks).
- **Golden/regression tests for reports** beyond the acceptance schema checks.
- **Sanitizers and static analysis:** ASan/UBSan (and TSan if threads), clang-tidy,
  clang-format, zero warnings; all four presets.
- **CI:** a GitHub Actions matrix that builds and runs tests, including sanitizer presets,
  without depending on stable cross-runner timings.
- **README:** usage, methodology and assumptions, the seed, the isolation guarantee for
  in-process mode, known limitations, and an honest comparison with `hyperfine` and Google
  Benchmark.
- **In-process mode behaviour** beyond rejecting an unknown callable: isolation, warmup,
  repetitions, throwing callables, and at least one demo workload.
- **Stretch goals** (optional): CI PR comment, SVG plot, p99 latency mode.

Deliver those as required by `assignment.pdf`.

---

## 14. Design freedom (what the spec does not fix)

- File/module layout, headers (e.g. `include/benchlab/`), class and function names, and data
  structures.
- The JSON parser implementation (hand-written recommended; line/column tracking is required).
- The PRNG and resampling implementation (bounded by §7.1).
- The statistical test choice and its exact implementation (bounded by §7.2; document it).
- The in-process callable registration API and its types (bounded by §5.6).
- The human summary layout on stdout (bounded by §3.2).
- Exact Markdown wording beyond §8.6, extra JSON fields, report formatting (pretty/compact).
- Diagnostics wording beyond §3.1 (must be actionable, name the offending field/value and carry
  the location).
- Implementation language features, helper libraries you write, and how you structure your own
  unit tests, fuzzing, CI and README.

If something in this specification is genuinely ambiguous, the acceptance tests and fixtures
are the tie-breaker; note the interpretation in your README or design notes.
Edge cases that neither the text nor a test settles (for example duplicate JSON keys, a
byte-order mark, `-0` on stdout, or `help` with an unknown word) are yours to decide: pick one
behaviour, document it and test it.
