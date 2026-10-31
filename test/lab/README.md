# Closed-loop navigation laboratory

For a change to the physical host, select its affected scopes explicitly with
`tools/test/development.py`: `lab-agent-body`, `lab-ground-physics`,
`lab-world-regression`, and the observation/admission contracts when their
inputs or update boundary change. The world regression selects only
`procedural_hills`, not every Lab scene. These consumers link
`rgn_lab_world`: terrain, obstacle sampling, scenario loading and the Jolt host
have one implementation; native navigation stays in `RGN::Native`.

`lab-agent-body` selects only the physical body/input contract. Driven-origin
checks use the public Motion overload and `NavigationDrivenStepOrigin`; the
target has no Engine internal include directory. These facts never grant a
physical parking/contact capability. Agent dimensions,
mass, speed, acceleration and goal tolerance must be finite. A zero cylindrical
half-height remains valid: the checked Jolt capsule factory represents it as a
sphere. The test covers three scales, three cylindrical heights and two motion
directions, actual floor contact, sleep, wake-up, return to rest and rejected
inputs without replacing a previous observation. It uses the scenario's existing
cumulative step horizon; zero commanded velocity brakes gravity too, so a drop
is not ballistic. These host checks do not qualify Engine navigation for every
body, other shapes or continuous/net physical V/A/J.

The Ground contract runs 24 flat-floor journeys (three scales, two axes, both
directions and an explicitly requested return), with actual terrain contacts,
zero-velocity arrival, stationary hold and wake-up. `PhysicsWorld::allowSleeping`
is an explicit synchronous host permission between steps. It never deactivates
or teleports the body. Jolt owns sleep/contact response; initialization preserves
the legacy non-sleeping policy. A zero velocity target brakes an active body
without resetting its sleep timer; a nonzero target wakes it. Observations retain
actual position, velocity and finite-difference acceleration. `active` reports
the solver's body state; cumulative `terrainContacts` is not a support normal.
Initialization pins immutable terrain and copies selected scenario inputs;
caller references may be reassigned or destroyed after the serialized call.

The [isolated contact replay experiment](../benchmarks/reports/lab-contact-replay-20261031/README.md)
compares five categories on Windows/Linux, including actual sleeping and moving
obstacle contacts. It retains solver state in a separate worker and never
restores the live source. This is not a new World/SDK API or parking capability;
its fixed topology/settings/time assumptions and unqualified integration are
explicit. Existing physical contracts and Ground refusals remain unchanged.

### Physical actuation configuration

The scenario's optional `gravity` vector owns world gravity in navigation
coordinates (Z up), before the selected agent `gravity_factor`. Optional agent
fields `linear_damping` and `maximum_linear_velocity` own physical drag and
the backend speed clamp. Their omitted defaults come from
[`runtime.labPhysics`](../../docs/configuration_reference.md), preserving the
historical host values. Navigation `maximum_speed` remains a requested motion
limit, distinct from the body's velocity clamp. New choices require the updated
Lab reader; an older reader does not implement these physical settings.

All components must be finite; drag and the velocity cap are nonnegative.
World admission also checks the cap's binary32 square. A zero cap requests zero
clamped linear velocity, not a pose lock, support grant or collision certificate;
contact position correction still belongs to Jolt. This is a force-stage clamp;
later contact impulses may change velocity. Step admission retains the
servo's invertible-damping requirement for the chosen interval. A rejected
interval consumes no physical time and never clamps the user's setting.

`scenario_keys.h` owns the format field identities; fixture literals and the
independent JSON schema retain the wire compatibility checks. Studio imports
scenario geometry and its documented agent profile fields; its own executor
does not replay Lab gravity, drag or the dynamic-body servo. These Lab settings
are not new native navigation modes or a promise of Studio physics parity.

The linear raised-box corner journey is **not qualified**. Reproduce its retained
failure separately with `rgn.lab-ground-physics <owned-output> --barrier`
(use the build’s MinGW environment on Windows).
It retains explicit refusals and exhausted 2,048-step fixture limits near corners;
the passing flat-floor CTest does not cover it. The existing prepared polyline
modes selected by `--barrier 7` or `--barrier 8` each finish 12/12 roundtrips per
OS with the same body/limits/horizon after the native exact-anchor correction.
See the [evidence and physical limitations](../benchmarks/reports/ground-exact-anchors-20261029/README.md).

Configure `RGN_LAB_TEST_OUTPUT_ROOT` to own the generated CTest outputs. Its
default preserves the existing build-local paths; WSL campaigns select Linux
`/tmp`, archive completed results, then restore their configured output root.
The Ground fixture writes only its bounded set of CSVs, checks write completion
and never cleans unrelated files. Running the test again replaces those outputs;
retain a failure before replaying it.

The runner validates the production navigation loop against independent Jolt
physics: seeded terrain, dynamic obstacle occupancy, deterministic route replay,
cardinal-connectivity oracle, movement commands, replanning, collision checks,
numeric stability, goal and time budgets. All existing scenarios remain active.

## Run

```sh
cmake --preset lab
cmake --build --preset lab
ctest --preset lab
# List physical scenarios without executing them:
ctest --preset lab -N
```

From PowerShell, use WSL for the same commands, or launch the existing editor:

```powershell
wsl cmake --preset lab
wsl cmake --build --preset lab
wsl ctest --preset lab
.\modules\rgn-studio\run.ps1 test\lab\scenarios\procedural_hills.json
```

For one scenario under Linux/WSL:

```sh
./build/Linux/lab/test/lab/rgn.lab \
  --scenario test/lab/scenarios/procedural_hills.json \
  --output /tmp/rgn-lab-procedural-hills --headless
```

The lab always runs headless. `--headless` remains accepted for existing callers;
`--live` and `--connect` have been removed with Rerun. The existing
[Navigation Studio](../../modules/rgn-studio/README.md) imports scenario geometry and
agent settings and provides its own execution, reports and timeline. Importing a
scenario does not replay the lab's recorded Jolt dynamics or moving obstacle.

## Retained evidence

CTest writes under `build/<OS>/lab/test/lab/artifacts/<scenario>`:

- `scenario.json`: the exact input definition.
- `summary.json`: stable CI verdict, checks, failure and measured metrics. The
  runner returns nonzero whenever a mandatory check fails.
- `events.ndjson`: timestamped start and outcome events.
- `frames.ndjson`: simulation step/time, positions, velocities, desired velocity,
  body half-extents, obstacle position, goal distance, clearance, separation,
  replans and contacts. Existing fields are retained.
- `geometry.ndjson`: source terrain triangles, timestamped discrete paths,
  sampled continuous trajectories and the obstacle motion envelope. Positions
  use native Z-up coordinates and `{x,y,z}` objects. Each line has a `type`;
  paths/trajectories have `points`, terrain has `triangles`, and the envelope has
  `center` and `half_extents`.

No SDK, external viewer or `.rrd` recording is required. Historical recordings
in old output directories remain untouched and are not evidence for a new run.
The laboratory checks agent-to-obstacle separation on every physics step and
fails below the scenario's `minimum_obstacle_separation`; zero Jolt contacts
alone do not satisfy that requirement.

For WSL campaigns, write live reports under Linux `/tmp`, then copy completed
evidence into the workspace to avoid Windows file locks.

## Add a scenario

Copy `procedural_hills.json` and validate against `scenario.schema.json`. The seed
controls terrain generation; budgets and failure thresholds are explicit.
Every JSON except `*.schema.json` is discovered as a separate CTest case on
configuration. Use `test/benchmarks/run_saved_benchmarks.sh` for saved benchmarks.

`gravity_factor` is explicit. Volumetric scenarios use zero because a 3D planner
may climb over geometry. A terrestrial scenario requires the Ground provider and
nonzero gravity; do not constrain a volumetric route after planning.

`terrain.static_boxes` adds oriented solids to the triangle mesh shared by
navigation and Jolt: ramps, platforms, bridges, tunnels and buildings.
Use `agent.snap_to_terrain: false` for explicit flight starts/goals and
`preferred_clearance_margin` for extra clearance without changing body radius.

Volumetric scenarios use spherical Jolt agents (`half_height: 0`) to match the
radius-based traversal contract. Capsule/box safety requires its own scenario;
changing only the physical collider does not establish shape-aware navigation.
