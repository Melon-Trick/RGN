# Native CPU flamegraphs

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
