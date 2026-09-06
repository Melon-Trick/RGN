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

Ground streaming is owned by `engine/streaming/ground/ground_navigation_stream.h` and the optional
`bts_ground_streaming` module. The Ground backend generates geometric portal connections; Engine
owns their graph IDs and publication. Ground cannot include the multi-domain planner. Writer scopes
require explicit `GraphTransaction::commit()`; abandoning a scope restores the previous graph.
Ground swaps prepared tile/portal metadata only after that commit. Refinement errors preserve the
coarse generation. Live state is available through `NavigationEngine::groundStreamState`, C ABI 1.26
`bts_navigation_engine_get_ground_stream_state`, and Java `GroundStream.state()`.
Unlike `lastUpdate()` (the historical synchronization result), this snapshot reports current active
and coarse tile counts, unfinished refinement batch size and refinement outcome. A successful read
does not imply successful refinement: inspect `refinementStatus` after pending reaches zero.
Budget rejection is reported separately from build or publication failure; published coarse tiles
remain available. Counts are maintained during publication, so reads do not scan tiles or allocate
native buffers. The snapshot takes the publication lock; it does not join the worker and is not a
lock-free latency guarantee. Remaining publication limitations are tracked in PUB-001 in `debt.md`.

Managed path-cache keys include `INavigationProvider::revision()`. Mutable providers publish
monotonically increasing revisions; Ground refinement advances its token after graph commit and
Surface exposes its existing graph revision. Immutable providers may keep the default zero;
unversioned mutable integrations must use explicit Engine invalidation. Sampling occurs outside
retention locks to avoid lock inversion with publication/reclamation. A query crossing a revision
change cannot repopulate the newer cache. Cache eviction is provider-wide because an edit can open
a better route away from the previous corridor. Existing MotionPlans retain their original
snapshots: cache coherence alone does not certify their continued validity after a publication.
Planning records provider identity/revision while estimating and materializing routes, including
portal adjustment. DomainSegment carries weak provenance, preserved through action splitting;
this does not keep a replaced provider's entire dataset alive. The service rejects mixed revisions
or publications during plan fitting. Before walking it checks remaining provider ranges;
replacement with an equal revision but different identity is also stale. Engine reports
`awaitingPath` and recalculates from the next observed position, without Java/Minecraft decisions.

An already engaged physical action is not restarted because of publication or a dirty notification.
Its original landing support is checked before stale-plan recovery. Changes restricted to consumed
provider ranges do not invalidate the remaining route. Cancellation clears pending recovery.
Registered transitions also carry native query provenance. Removing, disabling or updating one
invalidates plans that still need it, even when neither provider changed. Transaction rollback
restores both registration data and revision. Unrelated graph changes do not invalidate its token.
The service checks departures in execution order, excluding an already completed action; a future
link changed during a physical action is checked after landing. The per-link lookup is O(log T)
without allocation. This does not certify the jump's collision envelope or lock out future edits.
This is conservative stop/replan, not local recertification or a seamless trajectory splice. The
automatic recalculation and subsequent waypoints use the same scheduler as explicit async requests.
Request capture and result installation hold the Engine lock; route search and motion fitting do
not. The private ServicePlanning contract is shared with synchronous navigate, not a second planner.
Publication verifies the generational agent and current request identity. Cancellation, a newer
destination or an expired agent cannot be overwritten by a late worker. A full queue leaves automatic
recovery pending without falling back to synchronous search. Updates emit no movement while waiting.
This removes query/fitting work from the update lock, not every possible source of frame blocking:
explicit synchronous requests and world mutations still serialize with Engine operations.
The C++ provider vtable, DomainSegment and TransitionTraversal change and consumers must rebuild;
C/Java layouts remain
ABI 1.26 and already expose stale status and awaiting-path frames.

## Optional kinematic transition authoring

`engine/routing/navigation_kinematic_link_generator.h` owns the synchronous graph-publication
helper. `navigation/providers/navigation_kinematic_link_builder.h` produces ballistic/guided
candidate data from explicit volume snapshots without registering anything. Transition values
and validation live in `planning/core/navigation_domain_transition.h`.

The Engine helper publishes a generated batch through one graph transaction. An enclosing caller
transaction still controls final commit/rollback. `NavigationKinematicLinkReport::diagnostics`
contains generation counters; `links` contains assigned IDs and `status` reports rejected inputs
or observed source changes. The previous generator header under `navigation/providers` is removed.
Existing C/Java layouts do not change; this optional C++ helper has no direct C/Java endpoint.

These are candidates, not whole-world trajectory certificates: the historical collision checks
cover only segments within the endpoint volumes. Uncovered gaps and swept ballistic clearance
remain tracked in KIN-001. Ordinary volumetric navigation needs no authored fly links.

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

Domain-neutral query contracts live in `planning/core/i_navigation_provider.h`. Multi-domain
search, route composition and graph publication live in `planning/multi_domain`; they do not link
concrete Ground, Surface or SVO adapters. The SVO adapter is explicitly included through
`navigation/providers/volume_navigation_provider.h`. The product umbrella still exports both.
Motion consumes the Planning route contracts, without depending on provider implementations.
This is a C++ include-path migration only: class names, C ABI layouts and Java APIs are unchanged.

World owns sparse volumes, occupancy, clearance, hierarchy, raycasting, spatial queries,
chunk data/building, topology and volume persistence under `world/` in all three native trees.
For example, use `world/volume/volume_builder.h` and `world/raycasting/navigation_raycaster.h`.
The former `navigation/` paths have been removed, not kept as forwarding headers. Engine still
owns scheduling and publication; moving spatial data does not move those responsibilities to World.

The common operations keep direct, intention-revealing names: `connectRegions`,
`registerTraversalAction`, `captureGroundDebug` and `diagnosticRecords`. The lower public packages
remain supported for integrations that need complete algorithm policy:

- `NavigationService` exposes exact provider, request, transition and action policy;
- `GroundNavigationProvider`, `SurfaceNavigationProvider` and `VolumeNavigationProvider` expose
  backend-specific queries and debug data;
- planning, registries and query options remain available for offline tools and research.

This is deliberate progressive disclosure: the common workflow uses `NavigationEngine`; a
specialized integration can descend one layer without forking or bypassing the stack.
