# BeyondTheStars Minecraft platform

This directory is an isolated, event-first host for exercising BeyondTheStars
inside Minecraft Java Edition 1.21.11. Minecraft and Fabric types are confined
to `fabric-1.21.11`; every other module compiles and tests without launching the
game.

## Structure

- `common/contracts`: immutable frames, intents, actuations, events and host ports.
- `common/runtime`: deterministic typed event routing and tick orchestration.
- `common/world-mapping`: coordinate transforms and block-delta contracts.
- `common/movement-control`: world-relative direction to local movement axes.
- `common/camera-control`: optional movement-follow policy and bounded smooth view.
- `common/native-runtime`: the only bridge to the Java navigation SDK.
- `common/debug-visualization`: host-neutral HUD, 3D scene and navigation presentation models.
- `common/testkit`: reusable recorders plus platform-level deterministic tests.
- `fabric-1.21.11`: thin Fabric entrypoint, rendering, capture and actuation adapters.

Gradle keeps the short project coordinates (`:runtime`, `:native-runtime`, and
so on), while every reusable library is physically centralized below
`common/`. The executable Fabric adapter remains visibly separate.

The game must be launched with Java 22 or newer and
`--enable-native-access=ALL-UNNAMED` because the native SDK uses the stable Java
Foreign Function and Memory API.

## Build and test

From the repository root on Windows:

```powershell
.\platforms\minecraft\gradlew.bat -p platforms\minecraft clean test build
```

The remapped mod is written to
`fabric-1.21.11/build/libs/beyond-the-stars-minecraft-fabric-1.21.11-0.1.0-SNAPSHOT.jar`.
Unit and contract tests do not start Minecraft.

## Run the development client

The PowerShell launcher locates the native DLL, builds it when necessary and
starts the Fabric development client with native access enabled:

```powershell
.\platforms\minecraft\run_client.ps1
```

CLion's Gradle `fabric-1.21.11:runClient` task also discovers an existing
repository build automatically. Use the PowerShell launcher once when the
native library has not been built yet.

An explicit native binary can be selected without rebuilding it:

```powershell
.\platforms\minecraft\run_client.ps1 `
  -NativeLibrary C:\absolute\path\to\beyond_the_stars_c.dll `
  -SkipNativeBuild
```

The hook decorates Minecraft's logical `ClientInput`; it does not synthesize
keyboard keys or mutate the player's position. A world direction is projected
against the observed yaw every tick, so movement remains stable while the
camera follows independently. The camera command is applied at the end of the
client tick, after movement has consumed the matching projection.

## Client commands

The development client exposes client-side commands without server plugins:

```text
/bts goal <x> <y> <z>
/bts goal look
/bts stop
/bts status
/bts debug
/bts debug <true|false>
```

The visual debugger is enabled by default. Its HUD reports the current phase,
capture progress, target, route size, native diagnostics and Java heap usage.
The reusable `common/debug-visualization` framework owns responsive HUD models,
text overflow policy, the visual theme, immutable any-angle 3D scenes and the
navigation presenter. Fabric contains only render backends that translate these
models into Minecraft drawing and Gizmo calls. The presenter exposes the active
route, requested goal, streamed segment target, player origin and captured
corridor without importing a Minecraft or Fabric type.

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

Goal requests capture a five-chunk-wide corridor in bounded sixteen-chunk
windows. Only client-loaded chunks are read. Capture work and generated triangle
memory are budgeted; internal faces between full blocks are omitted. Ground
navmesh construction and pathfinding use a latest-request-wins worker with at
most one active and one queued operation. A distant destination is split at the
loaded frontier and replanned as movement streams the next corridor segment.

Another client-side module can still submit a native `NavigationPath` through:

```java
BeyondTheStarsMinecraftClient.instance().nativeMovement().setPath(path);
```

`setPath` copies the route into the movement controller. No Minecraft class is
allowed into the contracts, runtime, movement, camera, mapping or native bridge
modules.
