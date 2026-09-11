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
