# RGN Java SDK

Contributing to the SDK: [C++/Java development workflow](../../docs/sdk_development.md)
maps public contracts, native transport owners and composable validation scopes.

The Java package is a typed Java 25+ facade requiring native ABI 1.141. It uses the
standard Foreign Function and Memory API and negotiates the versioned native
dispatch table through `rgn_native_get_api`; it has no JNI glue and exposes no
native pointer.

Explicit stationary Ground cohort preparation is available through
`prepareStationaryGroundCohort`: retained terrain snapshots, caller-owned collective
ceilings and one shared ledger. The result owns native forecasts and full occupations;
it does not publish reservations or authorize movement. See the
[cohort contract](../../docs/stationary_cohort_preparation.md).

The per-agent controller's [short physical forecast](../../docs/movement_prediction.md)
is configured with `MovementControllerConfig.defaults().predictionSteps(32)`;
zero disables it. Pass that policy to the agent setup's `movement(...)` chain.

See [congestion and temporal reservations](../../docs/navigation_coordination.md) for native cost policies, departure scheduling and the per-agent execution gate with fluent configurations.

Physical CBS supports fixed quotas and automatic growth within user time/memory
limits: `ReservationCbsConfig.configure(c -> c.budget(ReservationCbsBudgetMode.TIME_AND_MEMORY).seconds(2).bytes(64L << 20))`.
The preview duration starts after route preparation and is checked cooperatively;
outer execution controls still cover preparation. Node/work counts are ignored
in automatic mode. The default and older constructors preserve fixed quotas.

Use [collective traffic arbitration](../../docs/traffic_routing.md) to compare and
atomically replace reserved routes with fluent traffic and scheduling limits.

Use [atomic group destinations](../../docs/group_navigation.md) to start or retarget
reserved agents together with `engine.navigateReservations(...)` and fluent limits.

See [reachability queries](../../docs/reachability_queries.md) for complete-route distances, connected samples and bounded Path sampling.

See [spatial queries](../../docs/spatial_queries.md) for projection, batches, deterministic
sampling and scratch budgets on live volumes or retained provider generations.
[Raycasts and cones](../../docs/raycast_queries.md) retain full native hit/traversal
results and share the same sources.

See [semantic areas](../../docs/semantic_areas.md) for priority-based areas, annotations
and retained native query policies across every navigation domain.

See [modifiers](../../docs/navigation_modifiers.md) for semantic regions, retained native
query policies and fluent usage/cost configuration.

See [world archives](../../docs/world_archives.md) for native binary persistence,
chunk boundaries, deltas and fluent preparation configuration.

See [incremental routes and flow fields](../../docs/incremental_routes.md) for retained native LPA*/D* Lite, bounded repair and fluent algorithm selection.
See [multi-agent CBS](../../docs/multi_agent_planning.md) for fluent per-agent bodies,
bounded joint search, cancellation and copied schedules with portal identities.

See [coarse routing](../../docs/coarse_routing.md) for connectivity graphs, shared
portals and descriptor-based chunk routes.

See [Surface streaming](../../docs/surface_streaming.md) for retained geometry loaders,
residency, rebuilding and shared queryable tile generations.

## Package

- JPMS module and root facade: `fr.vriege.rgn`
- Geometry values: `fr.vriege.rgn.geometry`
- Navigation domains: `fr.vriege.rgn.navigation.*`
- Native lifecycle and errors: `fr.vriege.rgn.runtime`
- Gradle group: `fr.vriege.rgn`
- Artifact name: `navigation`
- Current development version: `0.2.0-SNAPSHOT`

The SDK exposes the high-level `NavigationEngine`, generation-safe
regions, agents and links, zero-configuration Ground/Surface/Volume ingestion, synchronous paths, worlds,
immutable snapshots, bounded asynchronous scheduling, cancellation, trajectory fitting/sampling
and movement-command/progress generation. It also exposes immutable complete provider-route `MotionPlan`
captures and their native fitting/corridor/steering policies. `MotionPlan.diagnostics()` exposes
the fitting outcome and an optional domain/source/revision constraint identity, even for failed fits.
`segmentCount()`, `segment(index)` and `departure(index)` expose provider-local plans, original
route ranges and explicit action envelopes (directions, speeds, gravity and guidance points).
Every closeable segment capture survives the parent plan and Engine. Composite plans deliberately
have no single walkable curve through their actions. Ground off-mesh actions within a provider
are split into retained segments with exact source/link identities; `JavaMotionPlanTest`
verifies that these identities and corridor captures survive the ABI.
No blanket claim of complete C++ feature parity is made.

`queryCapabilities(domain)` describes a compiled built-in backend;
`engine.queryCapabilities(region)` describes the actual registered provider.
The immutable result classifies 26 option groups and each search algorithm as
supported, adapted, unavailable or unknown. See the [effective option matrix](../../docs/query_capabilities.md).

`QueryableNavigation` is the shared synchronous contract of `NavigationVolume`,
`GroundNavigation` and `NavigationSnapshot`, including the callback configuration
overload. Their request marshalling and Engine agent navigation use the same
`NativeQueries` implementation. Engine navigation retains its distinct execution
semantics. See [typed corridor capture](../../docs/navigation_corridors.md).

## Native avoidance and local intent

`createOrcaAvoidance` and `createContextSteering` create owned native simulations.
Both accept complete immutable policies or configuration callbacks, and share
`AvoidanceSystem` for participant removal, position, shape, preferred velocity,
intent, state and constrained stepping. Java contains no avoidance solver.

```java
import fr.vriege.rgn.geometry.NavigationShape;
import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.steering.SteeringMode;

try (var simulation = sdk.createContextSteering(s -> s.timeStep(0.05f).maximumNeighbours(32))) {
    long actor = simulation.addAgent(start, a -> a
            .shape(NavigationShape.capsule(0.4f, 0.5f, Vec3.UP))
            .maximumSpeed(3).maximumAcceleration(8).priority(2).group(7));
    // Repeat with the latest target at each simulation tick.
    simulation.setIntent(actor, s -> s.mode(SteeringMode.FLEE).target(threat).maximumSpeed(3));
    simulation.step(volume);
    var observed = simulation.state(actor);
}
```

The eight intent modes are stop, seek, arrive, flee, pursue, evade, orbit and
velocity matching. `sdk.steer` evaluates the same native policy without a solver;
that result is a preferred velocity, not a collision certificate. Intents are
reevaluated explicitly after observations; they do not install hidden timers.

| Configuration | Exposed native policy |
| --- | --- |
| `OrcaConfig` / `OrcaSetup` | Cadence, neighbour radius/count, horizon, default radius/speed |
| `OrcaAgentConfig` / `OrcaAgentSetup` | Sphere/capsule/box, speed, initial velocity, neighbour radius/count, horizon |
| `ContextConfig` / `ContextSetup` | Cadence, prediction, walls, path/continuity weights, stall/recovery thresholds, neighbours, default pair |
| `ContextAgentConfig` / `ContextAgentSetup` | Shape, speed, acceleration, priority, group, external integration ownership |
| `PairParameters` / `PairSetup` | Directed avoidance, separation and cohesion weights/distances, ignore flag |

ContextSteering exposes observed velocity updates, external obstacles, pair
overrides and recovery state. It requires a volume; its wall padding belongs to
`ContextConfig`. ORCA additionally supports `step()` in free space and
`step(volume, boundaryPadding)`. Context-only calls are absent from the ORCA Java
type; the equivalent wrong-backend C calls return `NOT_SUPPORTED`.

All calls on one simulation, including `close()`, must be serialized. Scratch
buffers are reused across ticks; state observations are immutable copies. Volume
handles are borrowed only during a step and must belong to the same SDK. Agents
are local to their simulation. Host-controlled obstacles are not integrated by
ContextSteering. Neither solver replaces the host's support/contact physics.

Numeric defaults come from `config/navigation.schema.json` for both C++ and Java.
CTest checks every C dispatch entry, production callers and all five avoidance
policies against the Java records/builders. The native-layout test and real FFM
simulation suite check the binary boundary and behavior. This declaration guard
does not prove coverage of C++ features which do not yet have a C ABI.
See [retained evidence](../../test/benchmarks/reports/navigation-modes-20260915/README.md).

For new integrations, configure directly in the owning call:

```java
try (var agent = engine.agent(a -> a.radius(0.4f).height(1.8f).speed(4f))) {
    agent.navigate(start, goal);
}
```

Use `engine.agent(a -> a.flight().speed(4f))` to permit flight for one agent.
`flight()` adds `NavigationDomains.VOLUME` without changing other agents or creating
world data. Replace permissions with `domains(...)` to revoke it.

Ground, Surface, Volume and connections accept the same callback style; the callback publishes
no intermediate resource and needs no terminal `.build()` or `.link()`. The existing immutable
records own validation. [Complete examples and collision lifetime](../../docs/navigation_engine.md#configure-in-one-call).

`NavigationPath.corridorCount()` and `corridor(index)` retain query-selected topology independently
of mutable debug captures. `NavigationCorridor` exposes source/span/baked-body metadata, ordered
cells (including discontinuities), vertices and actual detail triangles. Paged reads take a first
index and count, use one native call per buffer and return flat arrays for vertices/indices.
Captures share native payloads and survive the path and provider. They describe geometry at query
time, not a live-world guarantee or a swept-agent certificate. Close every native capture explicitly.
Use `PathQuery.between(start, goal, setup -> setup.corridor(4096))` to request a
bounded capture for any provider, including Volume. Metadata distinguishes surface
support from closed volume cells and retains source and coordinate-frame generations.
Zero preserves legacy extraction. [Contract and compatibility](../../docs/navigation_corridors.md).

Configure the native plan when creating an agent (all other follower settings are preserved):

```java
var motion = MotionPlanConfig.defaults().withMaximumCorridorTriangles(32_768);
var movement = MovementControllerConfig.defaults().withMotionPlan(motion);
try (var agent = engine.createAgent(AgentProfile.defaults(), movement)) {
    agent.navigate(start, goal);
    try (var plan = agent.motionPlan()) {
        var info = plan.info();
        var diagnostics = plan.diagnostics(); // NOT_ATTEMPTED, SUCCESS, or precise fitter failure
        if (info.status() == MotionPlanStatus.CERTIFIED_GROUND) {
            var sample = plan.sample(0);
        }
    }
}
```

`MotionPlanConfig` lives in `navigation.trajectory` and `MovementControllerConfig` in
`navigation.movement`. A low certification budget retains the original discrete route with an
explicit fallback status; it does not remove the route. Fitting radius is **additional** clearance
after Ground bake erosion, not the physical agent radius a second time. The vertical allowance
is additional to the native snapshot's raster resolution. Sampling a fallback returns `NOT_READY`.

For an explicit ordered choice of ordinary prediction policies, use
[`MovementController.prepare`](../../docs/movement_preparation.md) with a nonempty
list of `MovementPredictionMode` values, `MotionScheduleConfig` and `ExecutionControl`.
Inspect `PreparedMovement.info().status()` before requesting its forecast or an
independent initial controller. All trials share one step allowance, ledger and
deadline. Close the result and any exported controller separately. This does not
enable a Studio recovery policy or certify a changing world/other active peers.

For schedules already published in a reservation table,
[`Reservations.continuation`](../../docs/movement_continuation.md) captures an
owned native group executor. Advance the table to `info().nextSeconds()`, provide
all full observations and apply every controlled result together. Failed frames
return no partial output. Source controllers may close after capture; keep the
table clock owner live and close the continuation independently. This contract
requires exact native kinematics and performs no scheduling or automatic recovery.

## Validated guided links

For an authored guided link, supply the game's collision snapshot and let the kernel validate
and publish the complete descriptor:

```java
long transition = engine.links().addGuided(link, collisionSnapshot, agentRadius);
```

`collisionSnapshot` implements `TrajectoryConstraint`: `stamp()`, `contains(point)` and
`permitsSegment(start, end, radius)`. The last method certifies the **entire swept sphere**, not
sampled points. Unknown space must be rejected. Callbacks run synchronously on the calling thread
and are not retained after the method returns. Native checks geometry, endpoint agreement and
provider/collision revisions; Java does not duplicate those algorithms. Callback exceptions are
rethrown safely after returning from native, and closing the Engine from a callback is refused.
This is not physical landing certification, spline certification or automatic future invalidation.
Ordinary `connect`/`links().add` register authored data without this collision proof.

## Run the real integration test

On Windows, from the repository root:

```powershell
.\modules\rgn-java\run_tests.ps1
```

The runner locates or builds `RGN::CAPI` and the native ABI-layout
verifier, compiles every Java source with Java 25 compatibility and
`-Xlint:all -Werror`, then executes the complete dependency-free contract and
integration suite against the real DLL. An explicit binary can be selected
with:

```powershell
.\modules\rgn-java\run_tests.ps1 `
  -NativeLibrary C:\absolute\path\to\rgn_c.dll `
  -AbiLayoutTool C:\absolute\path\to\rgn.java-abi-layout.exe `
  -SkipNativeBuild
```

Linux/WSL uses:

```sh
bash modules/rgn-java/run_tests.sh
```

The suite verifies every Java-consumed native size and field offset against the
compiled C header. It also checks public value contracts, invalid native calls,
all search algorithms, cross-SDK ownership rejection, volume/path lifecycle,
trajectory fitting and sampling, movement commands, snapshots, bounded async
queries, cancellation races, scheduler counters and idempotent close/use-after-
close behavior.

## Use the SDK

Applications must enable native access. For the named module:

```text
--enable-native-access=fr.vriege.rgn
```

For classpath usage:

```text
--enable-native-access=ALL-UNNAMED
```

Select a library explicitly in production:

```java
RGN sdk = RGN.load(
    Path.of("/opt/rgn/lib/librgn_c.so"));
```

For development, `RGN.loadDefault()` reads the
`rgn.native.library` system property, then the
`RGN_NATIVE_LIBRARY` environment variable, then conventional
repository build paths.

All native owners implement `AutoCloseable`:

```java
import fr.vriege.rgn.RGN;
import fr.vriege.rgn.geometry.Bounds3;
import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.query.NavigationPath;
import fr.vriege.rgn.navigation.query.PathQuery;
import fr.vriege.rgn.navigation.world.NavigationVolume;
import fr.vriege.rgn.navigation.world.VolumeConfig;

Bounds3 bounds = new Bounds3(Vec3.ZERO, new Vec3(32, 32, 8));
try (NavigationVolume volume = sdk.createVolume(
         VolumeConfig.defaults(bounds, 0.5F));
     NavigationPath path = volume.findPath(
         PathQuery.between(new Vec3(1, 1, 1), new Vec3(24, 20, 3)))) {
    System.out.println(path.info());
}
```

The generated Javadoc is the normative Java integration guide. It documents
units, coordinate policy, lifecycle dependencies, thread-safety, error
handling, synchronous/asynchronous cases, trajectories, movement integration
and performance guidance.

## Build and Javadoc

Package-qualified type names belong in imports; use simple names in signatures,
methods and Javadoc, as required by [the repository conventions](../../convention.md).
`python tools/lint/check_java_imports.py` checks this rule; CTest and the Java
development scopes run it automatically.

The checked-in, checksum-pinned Gradle Wrapper builds the binary, source and
Javadoc jars without requiring a system Gradle installation:

```powershell
.\gradlew.bat :rgn-java:clean :rgn-java:build :rgn-java:verifyPublication
```

On Linux, macOS or WSL:

```sh
./gradlew :rgn-java:clean :rgn-java:build :rgn-java:verifyPublication
```

Generated reference documentation is written below
`build/gradle/rgn-java/docs/javadoc`. The verified Maven repository is written
below `build/gradle/rgn-java/verification-publication/repository`, unless the caller
selects another build directory. `-Prgn.java.verificationDir=<path>` selects a
dedicated output container independently; it must be empty or owned by this
verification protocol, never an existing user Maven repository. Symlinks/junctions
and foreign files are refused before cleanup. An external override is not erased
by Gradle `clean` and remains under the caller's retention responsibility.

The owner retains one validated repository and one candidate. Successful
publication atomically replaces the result after all five payloads match their
current build inputs and snapshot metadata. A failed candidate remains until the
next explicit publication replaces that attempt; archive diagnostics first when
needed. Move/retirement failures report whether the new result is visible, or
unknown if observation failed. No snapshot history accumulates. The legacy
`<build>/repository` directory is left untouched. Only this verification publisher
uses these rules; other repositories and `publishToMavenLocal` are unchanged.
Gradle validates packaging and Javadoc;
the repository runner remains the canonical real-native integration check.

La politique ORCA par agent expose aussi `velocityPlaneNormal(Vec3)` : zéro garde
l'évitement 3D ; une normale non nulle conserve la composante de la vitesse
préférée sur cet axe et résout l'évitement dans le plan orthogonal. Par exemple,
`agent -> agent.velocityPlaneNormal(Vec3.UP)` convient à un hôte dont le suivi du
sol détermine déjà la vitesse verticale. Ce choix reste propre à chaque agent.

Shared [spatial query callbacks](../../docs/query_policies.md) cover Ground, Surface and Volume,
including builders, queued ownership and failure propagation.

Host smoothing is available through `SmoothingSetup.strategy` and
`SmoothingConfig.withStrategy`; see [the shared contract](../../docs/smoothing_strategies.md).
On Windows, `run_tests.ps1 -OutputRoot` requires a dedicated directory containing
only its `main`/`test` class outputs; a native build or source directory is refused.

## Motion models

`sdk.motionModels()` creates ground-vehicle, six-degree-of-freedom and custom
models, plus retained registries. Configure built-ins with a setup callback;
all settings share generated native/Java defaults. A model integrates a state,
controls and environment for one time step. It does not install a physics runner
inside Engine. See [ownership, examples and errors](../../docs/motion_models.md).
The shared actuator driver is available through MotionModel.drive, with fluent
MotionDriverSetup configuration and measured model-call counts. Studio uses the
same implementation; see [driver settings and usage](../../docs/motion_driver.md).

See [tactical queries](../../docs/tactical_queries.md) for retained region graphs and ranking.

See [trajectory tracking](../../docs/trajectory_tracking.md) for retained autonomous maintenance.

See [autonomous navigation](../../docs/autonomous_navigation.md) for retained world/scheduler orchestration.

See [host provider services](../../docs/host_provider_services.md) for retained inspection and collision callbacks.

Formation targets use `sdk.formation(config -> ...)`, fluent agent/slot records,
optional route-cost matrices and copied results. See [formation contracts and examples](../../docs/formations.md).
Placement does not itself run physical navigation.

Le mode chaîné `agent(a -> a.noLocomotion())` conserve le chemin et ses mises à jour
sans commandes de mouvement ni actions ; [configuration et exemple](../../docs/navigation_observation.md).

`NavigationEngine.navigateFormation` (ABI 1.88) assigns targets using each agent's
fine paths and predicted physical travel duration, then atomically publishes the
reserved group. Both `placement().info().status()` and `admission().status()` must
succeed. Layout and scheduling accept fluent configuration consumers; generated
layouts take an empty slot list. See [group navigation](../../docs/group_navigation.md)
for ownership, quotas, indexing and execution limits.

Physical models also share [controller execution, forecasts and reservations](../../docs/driven_motion.md), including fluent `DrivenConfig` and group recovery.
`controller.driveWithReceipt(...)`, `controller.reservedDriveWithReceipt(...)` and
`agent.driveWithReceipt(...)` return the existing result plus optional immutable
native producer facts through `DrivenStepResult<T>`. Legacy methods and result
records remain available. A receipt does not authorize host actuation or certify
contacts; see [the qualified Java boundary](../../test/benchmarks/reports/java-driven-receipt-20261030/README.md).


`agent.snapshotPlayback()` capture une lecture native indépendante du trajet,
y compris une action externe déjà commencée. Les observations et acquittements
de cette capture n’avancent pas l’agent réel. Le handle se ferme avec
`try-with-resources` ; aucun algorithme n’est recopié en Java.
[Protocole et limites](../../docs/action_trajectories.md#lecture-isolée-dune-route-installée).

Physical intent admission selects the native terminal strategy fluently:
`c.forecast(AvoidanceForecastAlgorithm.STOPPING)` enables collective stopping;
`DESTINATION` preserves the previous default. Both share the native work, memory,
cancellation and publication contracts. See [physical avoidance](../../docs/physical_avoidance.md).
