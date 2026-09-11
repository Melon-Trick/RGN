# Native behavior and performance regression gate

Run this gate for native performance changes. It rebuilds a reference checkout and
the candidate with the same Release compiler/options, then replays their existing
tests and historical benchmarks. A nonzero exit blocks the CI job. Making that job
a required merge check is a repository setting, not configured by this script.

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
python3 -m unittest discover -s tools/test -p test_native_regression.py -v
python3 tools/test/run_native_regression.py \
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
  or 5 ms, using eight alternating pairs after warmup for every historical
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

`regression.json` starts with `passed: false` and becomes true only after every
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
