# Saved navigation benchmarks

This directory contains reproducible benchmark definitions rather than ad-hoc
command lines. Every scenario has a fixed seed, workload, correctness limits
and performance budget. Results are JSON documents suitable for diffing and
long-term trend storage.

The avoidance suites exercise actual three-dimensional reciprocal avoidance:
vertical exchanges, six-axis crossings, antipodal swarms, layered traffic,
dense volume swaps, heterogeneous sizes and speeds, mixed sphere/capsule/box
shapes, extreme agent scales, prediction horizons and navigation-boundary wall
pressure. Every workload is replayed and its quantized final-state hash must be
identical.

Run the complete saved suite from WSL after building the laboratory:

```sh
./test/benchmarks/run_saved_benchmarks.sh
```

The command discovers and executes every avoidance catalog and every native
`*_benchmark.cpp` program. The current inventory contains 20 avoidance cases
across two catalogs and 14 native performance programs. Those add clearance
propagation, registry dispatch, the complete navigation pipeline, kinematic
search, runtime scalability, world state, copy-on-write snapshots, production
runtime, volume queries, surface and ground-corridor planning, multi-domain
planning, continuous trajectories and 6-DoF motion. The default output is
`test/benchmarks/results`.

From PowerShell, list every benchmark definition by name without building or
running anything:

```powershell
.\test\lab\run_visual_tests.ps1 -ListOnly
```

Run only the complete saved benchmark inventory from PowerShell:

```powershell
.\test\lab\run_visual_tests.ps1 -BenchmarksOnly
```

The smoke avoidance suite is also part of CTest. Stress and native suites are
intentionally explicit so normal builds stay fast. Reviewed results live in
`baselines`; correctness thresholds remain in the catalogs and are always
versioned.

Wall-clock values are observations, not portable golden numbers. CI should
compare them with a tolerance appropriate to a pinned runner, while universally
stable checks—finite state, determinism, progress, penetration and bounds—are
hard pass/fail conditions.
