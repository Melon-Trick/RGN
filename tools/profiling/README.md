# Native CPU flamegraphs

## Reproducible analysis toolkit

The repository pins every optional analysis tool by immutable commit in
`analysis-tools.lock`. Fetching sources never changes the native dependency graph and stores all
checkouts under the ignored `tools/profiling/.cache/` directory. The default fetches only
FlameGraph, which the profiling runner actually uses:

```powershell
.\tools\profiling\bootstrap_analysis_tools.ps1
```

The other pinned tools are optional, rather than dependencies of the benchmark framework.
Fetch only the tools needed for a concrete investigation:

```powershell
.\tools\profiling\bootstrap_analysis_tools.ps1 -List
.\tools\profiling\bootstrap_analysis_tools.ps1 -Tool heaptrack,Bloaty
.\tools\profiling\bootstrap_analysis_tools.ps1 -All
```

Under Linux/WSL use `bootstrap_analysis_tools.sh --list`, repeated `--tool NAME`, or `--all`.
Unknown names are rejected before installation or download. Existing cached checkouts are retained.
Selection tests run without network access or system installation:
`python3 tools/profiling/test_analysis_bootstrap.py` under Linux/WSL.

On a fresh WSL installation, the same entry point can also install the system-side profilers and
documentation tools:

```powershell
.\tools\profiling\bootstrap_analysis_tools.ps1 -InstallSystem
```

The pinned kit covers complementary evidence rather than interchangeable viewers:

- Tracy: frame/job zones, locks and allocation lifetime;
- perf + FlameGraph, Samply and Hotspot: sampled CPU and hardware-counter analysis;
- heaptrack and Valgrind/Massif: allocation ownership and peak-memory analysis;
- Bloaty: code/data size attribution and duplicate-symbol detection;
- include-what-you-use: header ownership and pipeline-boundary auditing;
- Google Benchmark: stable microbenchmarks for isolated primitives.

Downloaded source is tooling input only. It must not be linked into the runtime unless a separate,
reviewed integration explicitly adds that dependency.

## Complementary measurements

Select the tool from the question being investigated. Keep its instrumented runs separate
from the unobserved timing triplets in `tools/test/NATIVE_REGRESSION.md`.
Use the same immutable binary, scene and configuration, retain the native JSON output,
and compare all non-timing fields. A faster-looking flamegraph or fewer instructions
alone does not establish an end-to-end speedup.

| Question | Tool and evidence | Interpretation |
| --- | --- | --- |
| Which instructions consume CPU? | `perf annotate --stdio --symbol SYMBOL -i perf.data` | Samples annotated with source/disassembly; a symbol without samples has no measured attribution. [perf documentation](https://perfwiki.github.io/main/tutorial/) |
| How much machine work is executed? | `perf stat -x ';' -e cycles,instructions,cache-references,cache-misses,branches,branch-misses -- COMMAND` | Retain event counts and running percentages; inspect unavailable or multiplexed events. [perf stat](https://man7.org/linux/man-pages/man1/perf-stat.1.html) |
| Which reads or branches can be removed? | `valgrind --tool=cachegrind --cache-sim=yes --branch-sim=yes --cachegrind-out-file=/tmp/cachegrind.out COMMAND`, then `cg_annotate` | Deterministic instruction/read accounting and simulated caches; not hardware timing. Explicitly enable cache simulation before requesting `Dr`/`D1mr`. [Cachegrind manual](https://valgrind.org/docs/manual/cg-manual.html) |
| Who allocates, how often, and what survives? | `heaptrack -o /tmp/heaptrack COMMAND`, then `heaptrack_print -f /tmp/heaptrack.gz -n 15` | Allocation callers, temporary allocations, heap peak and ownership. RSS includes profiler overhead; whole-world heap and a feature's PMR budget have different scopes. Confirm inline/merged symbol attribution against source before changing containers. [Heaptrack](https://github.com/KDE/heaptrack) |

Probe hardware events first (`perf stat -e cycles,instructions -- true`). WSL availability
depends on the host; retain probe failures instead of substituting a zero count.
Write live reports under Linux `/tmp`, then copy completed or failed evidence into the workspace.
For an isolated primitive, use a bounded fixture with an independently checked output;
confirm its benefit again on the original complete workload before integrating it.

[Retained multi-tool investigation](../../test/benchmarks/reports/hotspot-multitool-20261014/README.md)
includes PMU counters, Cachegrind, allocation stacks and controlled timing. The spatial
prototype was rejected despite fewer reads: non-regression passed, CPU improvement did not.

The profiling runner builds the complete native stack with optimization, debug
symbols, frame pointers and sibling-call preservation. Linux `perf` samples
user-space CPU cycles at 997 Hz; Brendan Gregg's FlameGraph renderer converts
the recorded stacks into interactive SVG files.

From PowerShell, profile every native benchmark:

```powershell
.\tools\profiling\run_flamegraphs.ps1
```

Profile one subsystem or list every accepted name:

```powershell
.\tools\profiling\run_flamegraphs.ps1 -List
.\tools\profiling\run_flamegraphs.ps1 -Benchmark navigation-pipeline -Repetitions 5
```

Each immutable run is stored below `build/profiling/runs/<UTC>-<commit>/` and
contains:

- `metadata.txt`: source, compiler, kernel, perf and renderer revisions;
- `perf.data`: reusable raw samples;
- `benchmark.txt`: the benchmark's own measurements;
- `stacks.perf` and `stacks.folded`: auditable intermediate stacks;
- `hotspots.txt`: a compact textual CPU report;
- `flamegraph.svg`: an interactive, searchable flamegraph.

The runner clones the official FlameGraph repository into the ignored build
tree and checks out the pinned revision recorded in the script. It never adds a
runtime or build dependency to the native package.

On a new Ubuntu/WSL machine, install perf once:

```sh
sudo apt-get update
sudo apt-get install linux-tools-generic
```
