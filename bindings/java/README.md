# BeyondTheStars Java SDK

The Java package is a typed Java 25+ facade requiring native ABI 1.28. It uses the
standard Foreign Function and Memory API and negotiates the versioned native
dispatch table through `bts_native_get_api`; it has no JNI glue and exposes no
native pointer.

## Package

- JPMS module and root facade: `fr.vriege.beyondthestar`
- Geometry values: `fr.vriege.beyondthestar.geometry`
- Navigation domains: `fr.vriege.beyondthestar.navigation.*`
- Native lifecycle and errors: `fr.vriege.beyondthestar.runtime`
- Gradle group: `fr.vriege.beyondthestar`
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
.\bindings\java\run_tests.ps1
```

The runner locates or builds `BeyondTheStars::CAPI` and the native ABI-layout
verifier, compiles every Java source with Java 25 compatibility and
`-Xlint:all -Werror`, then executes the complete dependency-free contract and
integration suite against the real DLL. An explicit binary can be selected
with:

```powershell
.\bindings\java\run_tests.ps1 `
  -NativeLibrary C:\absolute\path\to\beyond_the_stars_c.dll `
  -AbiLayoutTool C:\absolute\path\to\beyond-the-stars.java-abi-layout.exe `
  -SkipNativeBuild
```

Linux/WSL uses:

```sh
bash bindings/java/run_tests.sh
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
--enable-native-access=fr.vriege.beyondthestar
```

For classpath usage:

```text
--enable-native-access=ALL-UNNAMED
```

Select a library explicitly in production:

```java
BeyondTheStars sdk = BeyondTheStars.load(
    Path.of("/opt/beyond-the-stars/lib/libbeyond_the_stars_c.so"));
```

For development, `BeyondTheStars.loadDefault()` reads the
`beyondthestars.native.library` system property, then the
`BEYOND_THE_STARS_NATIVE_LIBRARY` environment variable, then conventional
repository build paths.

All native owners implement `AutoCloseable`:

```java
import fr.vriege.beyondthestar.BeyondTheStars;
import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.world.NavigationVolume;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;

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

The checked-in, checksum-pinned Gradle Wrapper builds the binary, source and
Javadoc jars without requiring a system Gradle installation:

```powershell
.\bindings\java\gradlew.bat -p bindings/java clean build verifyPublication
```

On Linux, macOS or WSL:

```sh
bash bindings/java/gradlew -p bindings/java clean build verifyPublication
```

Generated reference documentation is written below
`bindings/java/build/docs/javadoc`. The verified Maven repository is written
below `bindings/java/build/repository`. Gradle validates packaging and Javadoc;
the repository runner remains the canonical real-native integration check.
