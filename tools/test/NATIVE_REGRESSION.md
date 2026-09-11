# Native behavior and performance regression gate

Run this gate for native performance changes. It rebuilds a reference checkout and
the candidate with the same Release compiler/options, then replays their existing
tests and historical benchmarks. A nonzero exit blocks the CI job. Making that job
a required merge check is a repository setting, not configured by this script.

## Profiles and modules

The CLI delegates to `regression/engine.py`; `core.py` owns process reports,
metric comparisons and timing statistics. `cmake.py` owns CMake/CTest discovery.
None of these modules imports a Ground implementation. Domain checks are ordinary
processes registered in a policy and returning a fresh JSON approval.

```mermaid
flowchart LR
    CLI[CLI] --> Policy[JSON policy and validation]
    CLI --> Engine[Campaign engine]
    Policy --> Engine
    Engine --> CMake[CMake / CTest adapter]
    Engine --> Core[Shared comparisons and reports]
    Engine --> Ground[Streaming process]
    Engine --> Catalogs[Avoidance catalog process]
    Ground --> Core
    Catalogs --> Core
```

| Profile | Scope |
| --- | --- |
| `native-all.json` (default) | Full native suite, all 21 benchmark entries, streaming route parity, both saved avoidance catalogs |
| `native-full.json` | Full native suite and all 21 entries, plus streaming route parity |
| `native-core.json` | Native suite and 17 benchmark entries with Ground/avoidance/visual modules disabled |

Profiles inherit `native-common.json`. Objects merge recursively; lists replace.
Named checks merge as objects, so the all profile adds catalog validation without
copying the streaming command or shared thresholds. CI runs both `native-all` and
`native-core` on separate runners. The engine supports CMake single-configuration
and multi-configuration build trees. The supplied Ground/catalog adapters compile
Linux binaries; the core policy also allows Windows.

## Run locally on Linux or WSL

Choose the last reviewed commit as `REFERENCE_SHA`. Install the dependencies in
`tools/visualization/requirements.txt` in the Python environment used by CMake.

```sh
git worktree add --detach build/native-regression-reference "$REFERENCE_SHA"
for version in reference candidate; do
  source=.
  if [ "$version" = reference ]; then source=build/native-regression-reference; fi
  cmake -S "$source" -B "build/native-regression-$version-build" \
    -DCMAKE_BUILD_TYPE=Release -DBEYONDTHESTARS_NATIVE_BUILD_TESTS=ON \
    -DBEYONDTHESTARS_NATIVE_BUILD_BENCHMARKS=ON \
    -DBEYONDTHESTARS_NATIVE_VERIFY_BENCHMARKS=ON \
    -DBEYONDTHESTARS_NATIVE_ENABLE_GROUND=ON \
    -DBEYONDTHESTARS_NATIVE_ENABLE_AVOIDANCE=ON \
    -DBEYONDTHESTARS_NATIVE_VISUAL_EVIDENCE=ON \
    -DBEYONDTHESTARS_NATIVE_INSTALL=OFF
done
python3 -m unittest discover -s tools/test -p 'test*regression*.py' -v
python3 tools/test/run_native_regression.py \
  --policy tools/test/regression/profiles/native-all.json \
  --reference-build build/native-regression-reference-build \
  --candidate-build build/native-regression-candidate-build \
  --output build/native-regression-report --jobs 2
python3 tools/test/verify_native_regression_mutations.py \
  --build build/native-regression-candidate-build \
  --output build/native-regression-report/mutations
```

For a virtual environment, pass its absolute Python path to both configure calls
with `-DPython3_EXECUTABLE=...`. Finish other builds and heavy workloads before the
timing campaign. The gate finishes both builds before collecting timing samples.

## What fails the gate

- A missing, disabled, removed, skipped or failing historical test; the executed
  JUnit test names must match the CTest catalog. New tests are also executed.
- A failed existing benchmark contract, malformed output, duplicate metric,
  nonfinite measurement, or changed historical baseline. Numeric CMake bounds reject NaN,
  infinity, overflow and nonnumeric strings.
- A changed historical benchmark workload, missing executable, different build
  options or instrumentation. Workload/baseline changes require separate review
  and a suitable reference before their timing comparison can be accepted.
- A changed non-timing metric, including path sizes/checksums and geometry counts,
  or increased allocation/byte counters. Lower resource counters are accepted.
- A median process duration above the reference median plus the larger of 10%
  or 5 ms, using the configured alternating pairs after warmup for every historical
  benchmark. The 5 ms allowance covers startup noise for small executables.
- Different serialized native routes in the 29 streaming query variants, a
  streaming median regression above 10%, or any measured streaming query series
  above its reviewed absolute ceiling (currently 320 ms for 32 queries).

Timing telemetry is excluded from exact functional equality. Whole-process timing
does not isolate every internal phase; the streaming query series has its own
measurement and threshold. These checks cover the retained fixtures and measured
resources, not all possible worlds or all memory/concurrency errors. Existing
sanitizer, Windows and Java workflow jobs remain complementary.

## Evidence and CI

`regression.json` includes the fully resolved policy and its SHA-256. It starts with `passed: false` and becomes true only after every
stage succeeds. It records build configuration, baseline/workload hashes, test
counts, individual samples, policy limits and failures. Stage logs, JUnit files,
streaming route captures and comparison results are retained beside it. A failed
run cannot reuse an earlier success report.

The `native.yml` job selects the PR base commit or the previous pushed commit,
builds both on the same runner, and uploads the report even on failure. Candidate
visual evidence is uploaded with it. Hosted execution remains subject to runner
availability and machine noise; inspect the paired samples before rerunning a
failure, and never loosen a baseline merely to turn the job green.

The guard's own tests exercise the real CMake checker and archived native benchmark
data, including corrupted results and reversed PERF-001 timings. They complement
the full native replay; they do not replace it.

CI also compiles two deliberately faulty copies of the real 250,000-triangle
streaming benchmark in the output directory: one alters the native result counter,
the other adds 400 ms inside the timed query series. The comparator must reject
each for its intended fault. Production sources and baselines are never mutated.

New tests and benchmark contracts run on the candidate; the report lists additions.
Historical benchmarks retain their paired comparison. A new workload has no
before/after history until a reviewed version containing it becomes the reference.

## Configure or extend

Use `--policy FILE.json` to select a reviewed policy and `--source PATH` to run
against another CMake source tree. Build directories, CMake/CTest executables,
output directory and build/test parallelism remain CLI parameters. Policies are
strict: unknown keys, duplicate JSON keys, inheritance cycles, invalid regular
expressions, nonfinite limits and zero rounds/timeouts fail before native work.

The version 1 policy contains:

| Section | Settings |
| --- | --- |
| `build` | Configuration, required/equal cache values, generated manifest path, additional benchmark variants and arguments |
| `tests` | Benchmark test pattern and required test families |
| `protected_files` | Historical baseline/workload globs whose contents must stay unchanged |
| `metrics` | Timing/resource metric patterns; other metrics require exact equality |
| `timing` | Alternating pairs, warmups, maximum median regression, startup jitter allowance |
| `timeouts` | Build, test, benchmark and extension process limits in seconds |
| `checks` | Named argument arrays, relative JSON result path and the keys leading to a literal `true` |

Example of a local profile inheriting a reviewed profile in the same directory:

```json
{
  "extends": "native-core.json",
  "name": "core-long-run",
  "timing": {"rounds": 16, "warmups": 2}
}
```

Changing a policy changes its recorded fingerprint. Review threshold/pattern
changes as code; do not reduce coverage or raise tolerances merely to get a pass.
The `equal_cache` flag names expand `{configuration}` to the active uppercase
CMake configuration, so a derived Debug profile compares Debug flags.
The shared defaults preserve eight pairs, one warmup, +10%/5 ms and the streaming
baseline's 320 ms ceiling. No historical bound is loosened by modularization.

Commands are argument arrays executed without a shell. Available placeholders are
`python`, `tools`, `reference_source`, `candidate_source`, `reference_build`,
`candidate_build`, `output`, `compiler`, `configuration`, `rounds`, `warmups`,
`maximum_regression_percent`, `jitter_ms`, and
`reference_benchmarks[name]` / `candidate_benchmarks[name]` for executable paths.
Check paths must stay inside the output directory. Their prior JSON is invalidated
before execution, and exit zero alone never approves the check.

The catalog adapter compiles the existing `test/benchmarks/src/avoidance_benchmarks.cpp`
against each native library, using each checkout's headers. It discovers both saved
catalogs, enforces their native validity/determinism checks, compares all functional
metrics exactly (including progress ratios and final-state hashes), and compares
paired per-scenario times. It does not build or require the laboratory GUI/Jolt.
All native programs, the `link-publication` variant and all 20 saved catalog
scenarios are therefore assembled by the default profile.
