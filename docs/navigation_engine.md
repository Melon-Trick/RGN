# Navigation engine facade

`NavigationEngine` is the recommended native integration boundary. It turns the complete native
stack into one owned workflow: register or build navigable regions, create agents, request motion,
apply frame outputs, and inspect routes or diagnostics.

## Layering contract

The native stack is intentionally organized from product API to algorithms:

```text
application / Minecraft adapter
        |
        v
engine                  product facade, presets and managed-region cache
        |
        v
engine/session          provider graph and route lifecycle
engine/scheduling       snapshot queries and stable-priority work queues
engine/world            publication of navigable snapshots and modifiers
engine/streaming         streamed regions and resolution policy
        |
        v
motion                  plans, actions, tracking and movement commands
        |
        v
providers + ground + surface + volume
        |
        v
planning + world + foundation
```

`native/internal` is not another architectural layer. It contains private implementation headers
for the public modules above. It is added to implementation targets as a private include path, is
never installed, and public headers are checked at configure time for internal include leaks.

The facade itself has a private `native/internal/beyond_the_stars/engine` state and a dedicated `bts_engine`
object module. Lower modules are forbidden from including it. This keeps the dependency direction
strict while the installed product remains the single `BeyondTheStars::Native` library.

Public C++ headers use `beyond_the_stars/engine/` and `beyond_the_stars/planning/`.
Engine also groups `agents`, `routing`, `persistence`, `events`, `diagnostics`, `registry` and
`plugins` by their orchestration responsibility. The compiled runtime, registry, plugin,
diagnostic and facade submodules retain separate dependency boundaries within this pipeline.
The nearest declared subpackage owns each source; a parent folder grants no extra dependencies.

The former `navigation/engine`, `navigation/pathfinding`, `navigation/runtime`, `navigation/events`,
`navigation/observability`, `navigation/registry` and `navigation/plugins` paths are retired without
forwarding headers. Query observer contracts live in `planning/core`; registry compilation lives
in `engine/registry`, with no upward compatibility forward in Planning. This source-level migration
does not alter C ABI layouts or Java package names.

## Common workflow

```cpp
using namespace beyond_the_stars;

NavigationEngine navigation;
const NavigationRegionResult world = navigation.buildGround(geometry, worldBounds);
const auto agent = navigation.createAgent();

if (world && agent) {
    const NavigationStartResult move = navigation.navigate(*agent, position, destination);
    if (move) {
        const NavigationEngineFrame frame = navigation.update(*agent, movementState, deltaTime);
        // Apply frame.movement in the host integration.
    }
}
```

The default ground preset derives the navmesh agent dimensions and enables bounded automatic
step, jump and fall link generation. The exact `GroundBuildSettings` overload remains available
when an integration needs precise BTS Ground policy. A custom backend is registered explicitly
with `registerProvider`.

## Why this shape

Professional navigation products distinguish authoring/build data, query data, agent following,
and host-specific movement. Mercuna exposes octree volumes and high-level navigability/path calls;
Unity exposes surfaces, agents and links; Unreal separates navigation data from path following.
BeyondTheStars follows those proven boundaries while retaining a single engine facade over ground,
surface and volumetric providers.

The facade does not absorb algorithms or Minecraft behavior. Camera/key synthesis, block collision
collection and Minecraft actions remain in the adapter. The native layer owns geometry-derived
navigation, cross-provider topology, path semantics, motion intent and diagnostics.

## Specialized APIs

The common operations keep direct, intention-revealing names: `connectRegions`,
`registerTraversalAction`, `captureGroundDebug` and `diagnosticRecords`. The lower public packages
remain supported for integrations that need complete algorithm policy:

- `NavigationService` exposes exact provider, request, transition and action policy;
- `GroundNavigationProvider`, `SurfaceNavigationProvider` and `VolumeNavigationProvider` expose
  backend-specific queries and debug data;
- planning, registries and query options remain available for offline tools and research.

This is deliberate progressive disclosure: the common workflow uses `NavigationEngine`; a
specialized integration can descend one layer without forking or bypassing the stack.
