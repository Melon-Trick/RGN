# BeyondTheStars Minecraft platform

This directory is an isolated, event-first host for exercising BeyondTheStars
inside Minecraft Java Edition 26.1. Minecraft and Fabric types are confined
to `fabric-26.1`; every other module compiles and tests without launching the
game.

## Structure

- `common/contracts`: immutable domain contracts, grouped by `camera`, `capture`,
  `diagnostics`, `movement`, `navigation`, `player` and `world`.
- `common/runtime`: deterministic typed event routing and tick orchestration.
- `common/commands`: immutable host-neutral command trees, typed arguments and handlers.
- `common/world`: coordinate transforms and block-delta contracts.
- `common/movement`: world-relative controls and compiled movement primitives.
- `common/camera`: camera policy, controllers and rotation strategies.
- `common/navigation`: SDK bootstrap, profiles, planning sessions, diagnostics and route following.
- `common/replay`: offline runner for versioned navigation cases captured by diagnostics.
- `common/diagnostics`: structured reports, codecs and persistence sinks.
- `common/presentation`: host-neutral HUD, 3D scene and navigation presentation models.
- `common/testkit`: reusable recorders plus platform-level deterministic tests.
- `fabric-26.1`: thin Fabric entrypoint, rendering, capture and actuation adapters.

Gradle mirrors that ownership hierarchy through coordinates such as
`:common:runtime` and `:common:navigation`. The executable Fabric adapter remains
visibly separate and is the only layer allowed to import Minecraft or Fabric.

## Responsibility boundaries

| Layer | Owns | Must not own |
| --- | --- | --- |
| Native kernel | navigation algorithms, routes, trajectories, controller state, generic progress/stall policy, recovery diagnostics | Minecraft blocks, keys, camera or rendering |
| C ABI | versioned data transport, opaque handles and explicit lifetime/error contracts | navigation decisions or host policy |
| Java binding | typed ABI marshalling, resource ownership and native facade objects | duplicated pathfinding/following algorithms or Minecraft semantics |
| `common/navigation` | coordinates, profiles and translation between SDK results and Minecraft-neutral platform contracts | Fabric/Minecraft implementation types or native-internal classes |
| Minecraft movement/camera | executable primitives, collision-envelope corridor checks, ZQSD actuation and view behavior | route search or generic stall classification |
| Fabric adapter | world capture, game events, concrete input and render backends, composition root | reusable navigation policy |

The distinction is observable in recovery. Lack of progress along an assigned route is classified
by the native `MovementController`, because it is meaningful for every host. Leaving a corridor
compiled from Minecraft walk/jump/fall primitives remains in `common/navigation`, because only the
Minecraft adapter knows whether that corridor is physically executable. The Java binding exposes
both native commands and native progress as immutable values; it does not reinterpret either one.

`verifyArchitecture` enforces these imports: platform code cannot reach binding internals, public
SDK imports are restricted to the navigation/replay adapters and the Fabric composition root, and
common modules cannot import Minecraft or Fabric classes.

The game must be launched with Java 25 or newer and
`--enable-native-access=ALL-UNNAMED` because the native SDK uses the stable Java
Foreign Function and Memory API.

## Build and test

From the repository root on Windows:

```powershell
.\platforms\minecraft\gradlew.bat -p platforms\minecraft clean test build
```

The remapped mod is written to
`fabric-26.1/build/libs/beyond-the-stars-minecraft-fabric-26.1-0.1.0-SNAPSHOT.jar`.
Unit and contract tests do not start Minecraft.

## Run the development client

The PowerShell launcher starts the Fabric development client with native access
enabled:

```powershell
.\platforms\minecraft\run_client.ps1
```

Gradle's `fabric-26.1:runClient` task owns an isolated, full-stack native
runtime build for the current host. It configures and incrementally rebuilds
that runtime before every launch, then injects its exact absolute path. This
prevents a stale DLL or shared object from a different preset or ABI from being
selected accidentally, whether the task is started from CLion or the launcher.

An explicit native binary can be selected without rebuilding it:

```powershell
.\platforms\minecraft\run_client.ps1 `
  -NativeLibrary C:\absolute\path\to\beyond_the_stars_c.dll `
  -SkipNativeBuild
```

The hook decorates Minecraft's logical `ClientInput`; it does not synthesize
physical keyboard events or mutate the player's position. Movement is
keyboard-first: the requested world direction is quantized to the nearest of
the eight ZQSD chords relative to the observed yaw, and the matching local axes
produce that world direction immediately. The camera then catches up smoothly
to the requested direction without selecting or changing the route. Lateral
and backward travel therefore remain real Q/D/S inputs while the view is still
turning instead of every direction degenerating into Z. The camera command is
applied at the end of the client tick, after movement has consumed the matching
projection.

## Client commands

The development client exposes client-side commands without server plugins:

```text
/bts goal <x> <y> <z>
/bts goal look
/bts stop
/bts status
/bts report
/bts debug
/bts debug <high|medium|low|none>
/bts camera
/bts camera strategy <mode>
/bts camera yaw <mode>
/bts camera pitch <mode>
/bts camera easing <curve> <duration-seconds>
/bts camera spring <frequency-hz> <damping-ratio>
```

Commands are declared once in `common/commands`. The Fabric
adapter only translates this immutable catalog to Brigadier nodes, arguments
and completion candidates. Command behavior and command structure therefore no
longer live inside a monolithic registration callback, and another Minecraft
adapter can reuse the same catalog without importing Fabric.

### Camera rotation strategies

Camera smoothing is selected independently for yaw and pitch and runs only in
`common/camera`; the Fabric adapter merely interpolates between logical
ticks for rendering. Changing the camera strategy never changes route selection
or the ZQSD movement chord. `/bts camera` prints both active profiles.

The seven built-in modes are:

- `snap`: immediate, primarily for deterministic debugging;
- `constant_speed`: predictable angular rate with no ease-in;
- `exponential`: frame-rate-independent continuous target tracking;
- `timed_easing`: a fixed-duration transition using a selected normalized curve;
- `critically_damped`: fastest second-order response without overshoot;
- `damped_spring`: configurable physical response, including deliberate overshoot;
- `jerk_limited`: bounded speed, acceleration and jerk for the most natural continuous tracking.

The Minecraft default is `jerk_limited` for yaw and `critically_damped` for
pitch. This keeps horizontal turns organic while preventing vertical bounce.
The spring damping ratio has its usual physical meaning: below `1` overshoots,
`1` is critical, and above `1` is overdamped.

`timed_easing` exposes 33 curves: linear, smoothstep and smootherstep; sine,
quadratic, cubic, quartic, quintic, exponential and circular `in`, `out` and
`in_out`; plus back, elastic and bounce `in`, `out` and `in_out`. Command
completion lists their exact lowercase names. For example:

```text
/bts camera strategy jerk_limited
/bts camera yaw constant_speed
/bts camera pitch critically_damped
/bts camera easing smootherstep 0.35
/bts camera spring 4.0 0.72
```

`RotationSmoothingStrategy` is the extension contract, while
`RotationSmoothingProfile` is immutable configuration and
`RotationSmoothingStrategies` is the explicit built-in composition factory.
State is owned by each controller instance; switching profiles constructs fresh
strategies so velocity from one algorithm cannot leak into another.

The visual debugger defaults to `medium`. `low` keeps the player, goal and route
visible. `medium` adds the route-chunk grid, a bounded sample of the captured
triangle soup, native corridor cells and used traversal arcs, capture bounds,
movement primitives and live guidance. `high` shows route and padding chunks
with their live pending/capturing/captured/unavailable state, up to 50,000
evenly sampled capture triangles, Detour tiles and baked polygon cells,
explored/frontier query state, projection anchors, and a bounded set of
generated off-mesh links drawn as traversal arcs. These native layers remain
available for both successful and failed queries.
`none` disables the HUD and 3D scene. The HUD reports the current phase, capture
progress, displayed/total triangle counts, selected chunks, target, route size,
native diagnostics and Java heap usage.
The reusable `common/presentation` framework owns responsive HUD models,
text overflow policy, the visual theme, immutable any-angle 3D scenes and the
navigation presenter. Fabric contains only render backends that translate these
models into Minecraft drawing and Gizmo calls. The presenter exposes the active
route, requested goal, streamed segment target, player origin and captured
corridor without importing a Minecraft or Fabric type.

## Failure reports

Every terminal navigation failure produces one versioned JSON report under
`beyondthestars/failure-reports` in the active Minecraft game directory. The
report ID is displayed in the HUD and `/bts report` prints the latest report's
absolute path. Repeated publications of the same failed state are deduplicated.

When the attempt reached world capture, the reporter also writes a compressed
`<report-id>.btscase` sidecar. It contains the complete captured triangle soup,
capture bounds, streamed planning target, requested target, player collision
envelope and movement capabilities. The JSON names the matching sidecar but
keeps the large geometry out of the human-readable report.

Replay a case through the same Minecraft profile and public `NavigationEngine`
facade without launching the game:

```powershell
.\gradlew.bat :common:replay:runCase `
  -PreplayCase=C:\absolute\path\BTS-example.btscase `
  -PnativeLibrary=C:\absolute\path\beyond_the_stars_c.dll
```

The runner shares the live client's bounded refinement retry: after a failed query
with refinement pending, synchronize once and make one final attempt. Cancellation
is never retried. Monolithic builds are failure diagnostics only.

The command reports `query_attempts` and separate phase timings: `build_ms` includes
refinement, `query_ms` sums only streaming `agent.navigate` calls, `snapshot_ms`
measures route/plan copies, and `diagnostic_ms` includes debug and the monolithic
comparison. Agent setup and teardown are excluded. These fields are also aggregated
by the corpus command. Cases promoted into source control become regression fixtures;
automatic captures remain observations until their expected result has been reviewed.

Replay native planning for every capture in one directory with one command:

```powershell
.\gradlew.bat :common:replay:runCorpus `
  -PreplayCorpus=C:\absolute\path\failure-reports `
  -PnativeLibrary=C:\absolute\path\beyond_the_stars_c.dll
```

The corpus fails if a grounded capture cannot produce a native route and MotionPlan.
Captures taken while the player is airborne are reported separately as skipped: the
live Ground lifecycle waits for ground contact before querying. Motion segment counts
report native plan structure; replay does not execute Minecraft physics.

Run the native replay regressions with `:common:replay:nativeIntegrationTest` and
`-PnativeLibrary` pointing to the current library. They cover refinement, cancellation,
isolated timings and a local passage edit; they do not replace the captured-case corpus.

## Navigation configuration

On first launch Fabric creates `config/beyondthestars-navigation.properties`. It is the single
user-owned policy for capture, Ground mesh quality and budgets, query limits, agent dynamics and
bounded recovery. Run `/bts config` to see the effective file and the most important live values;
edit the file and restart the client to apply changes.

`capture.maximum-triangles=250000` is the Java world-capture ceiling shown while Minecraft scans
collision geometry. `ground.maximum-triangles=4000000` is a separate native safety ceiling. The
latter must be at least as large as the former. Invalid or unsafe values are reported in the log and
replaced individually by safe defaults. Every failure report and `.btscase` records the complete
effective settings snapshot, so an offline replay remains reproducible after the local configuration
changes.

Reports contain the native or Java failure type, bounded stack trace, runtime
versions, player frame and capabilities, raw native route, compiled movement
plan, latest guidance and input, most recent blockage, and bounded navmesh query
evidence. The route is published before movement-plan compilation, so a rejected
segment remains present in the artifact. Files are written through a temporary
file and atomically moved into place where the filesystem supports it. Reporting
errors are surfaced in the HUD and log but never abort the client event loop.

When a native endpoint projection fails, the debugger draws its exact query
point and projection range in red, candidate walkable input triangles in
yellow, and the current player offset as an arrow. The HUD reports local input
counts alongside native polygon statistics: no yellow candidates points to the
Minecraft capture or an airborne/non-walkable start, while visible candidates
that still fail projection narrow the investigation to bake clearance, erosion
or native rasterization.

Other client mods use the stable facade without publishing platform events or
accessing native resources directly:

```java
long request = MinecraftNavigation.navigateTo(400.0, 60.0, 400.0);
NavigationStatus status = MinecraftNavigation.status();
MinecraftNavigation.stop();
```

Goal requests capture a user-configured streaming corridor with bounded route
windows. Only client-loaded chunks are read. Capture work and generated triangle
memory are budgeted; internal faces between full blocks are omitted. Ground
navmesh construction and pathfinding use a latest-request-wins worker with at
most one active and one queued operation. A distant destination is split at the
loaded frontier and replanned as movement streams the next corridor segment.

Another client-side module can still submit a native `NavigationPath` through:

```java
BeyondTheStarsMinecraftClient.instance().routeFollower().setPath(path);
```

`setPath` copies the route into the movement controller. No Minecraft class is
allowed into any `common` module. The navigation module is split by responsibility:
`bootstrap`, `config`, `concurrent`, `diagnostics`, `following` and `session`.
