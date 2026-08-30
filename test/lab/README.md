# Closed-loop navigation laboratory

This runner validates a complete control loop rather than replaying a prepared
path:

1. generate a seeded heightfield and feed the same samples to navigation and physics;
2. build a BeyondTheStars volume and install both a moving oriented-box
   occluder and its conservative motion envelope;
3. compare the primary query with deterministic replay and an independent
   cardinal-connectivity oracle;
4. convert the route to a continuous trajectory when validation permits it;
5. apply BeyondTheStars movement commands as forces to a dynamic Jolt capsule;
6. update and replan around the independently simulated kinematic obstacle;
7. fail on divergence, non-finite physics, obstacle contact, timeout or missed goal.

## Run headless

```sh
cmake --preset lab
cmake --build --preset lab
ctest --preset lab
```

The procedural hills scenario writes `summary.json`, `events.ndjson`,
`frames.ndjson`, the
exact `scenario.json` and `telemetry.rrd` below
`build/lab/test/lab/artifacts/procedural_hills`.
`summary.json` is the stable CI contract and the process returns non-zero when
any mandatory check fails.

## Inspect live

From PowerShell, the dynamic launcher discovers every scenario JSON in
`test/lab/scenarios`, builds the WSL laboratory, installs the pinned Windows
viewer when needed and opens each run in sequence:

```powershell
.\test\lab\run_visual_tests.ps1
```

List the complete test inventory or run only selected visual scenario
identifiers:

```powershell
.\test\lab\run_visual_tests.ps1 -ListOnly
.\test\lab\run_visual_tests.ps1 -Scenario procedural_hills,large_agent -SkipBuild
```

`-ListOnly` enumerates all three families discovered from the repository: the
visual laboratory scenarios, every avoidance case from every saved catalog,
and every native performance benchmark source. No inventory is hard-coded in
the launcher.

Run the visual scenarios followed by every saved headless benchmark, or run
only the benchmarks:

```powershell
.\test\lab\run_visual_tests.ps1 -RunBenchmarks
.\test\lab\run_visual_tests.ps1 -BenchmarksOnly
```

Use `-SkipBuild` only when the current sources have already been built. Visual
artifacts are written below `test/artifacts/visual`; benchmark reports are
written below `test/benchmarks/results`.

Files ending in `.schema.json` are ignored. Therefore adding a valid scenario
JSON to the scenarios directory automatically includes it in the next visual
run and registers it as a headless CTest scenario on the next configuration.

From WSL or Linux, a single live scenario can be started directly:

```sh
./build/lab/test/lab/beyond-the-stars.lab \
  --scenario test/lab/scenarios/procedural_hills.json \
  --output test/artifacts/live \
  --live
```

Install the checksum-verified native viewer once:

```sh
./tools/rerun/install_viewer.sh
```

The live command opens Rerun directly. Its 3D view and simulation timeline are
preconfigured by the recording; no URL, frame or panel needs to be selected.

The launcher opens one viewer, records every selected scenario into that same
viewer with a stable human-readable scenario name, and never waits for
terminal input. Simulation frames are generated as fast as the host permits
while retaining exact simulation timestamps. Select a recording in Rerun and
use its timeline play button to replay the agent at the desired speed. The
resulting RRD files can also be opened directly, while NDJSON remains the
neutral and script-friendly telemetry export.

Roof vertices are rendered translucent in the laboratory so enclosed mazes,
tunnels and vertical shafts remain inspectable without weakening their
navigation or physics collision geometry.

The thin blue line is the discrete search path. The thicker yellow line is the
collision-validated continuous trajectory actually consumed by the movement
controller. Both are versioned on every successful replan. The laboratory also
records the geometric agent-to-obstacle separation on every physics step and
fails a scenario below its explicit `minimum_obstacle_separation`; a zero Jolt
contact count alone is not accepted as visual safety proof.

## Add a scenario

Copy `procedural_hills.json`, keep it valid against `scenario.schema.json`, and
change only data. The seed controls terrain generation, while all budgets and
failure thresholds are explicit in the scenario. New regression scenarios
should be registered as separate CTest cases rather than hidden inside the
runner.

`gravity_factor` is explicit. The bundled volumetric scenario uses `0` because
a 3D planner may climb over terrain and obstacles. A terrestrial scenario must
use the ground provider and a non-zero gravity factor instead of silently
constraining a volumetric route after planning.

`terrain.static_boxes` adds oriented solid structures to the shared triangle
mesh consumed by navigation, Jolt physics and Rerun. It is used for ramps,
platforms, bridges, tunnels and buildings. Set `agent.snap_to_terrain` to
`false` for explicit flight starts and goals, and use
`preferred_clearance_margin` to request additional route clearance without
changing the physical agent radius.

The volumetric scenarios use spherical Jolt agents (`half_height: 0`) because
the production traversal contract currently accepts an agent radius. A capsule
or box in the physics oracle would claim shape-aware path safety that the query
does not yet provide. Shape-aware agent traversal requires its own scenario and
must not be approximated by changing only the physics collider.
