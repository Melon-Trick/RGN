# Navigation engine facade

`NavigationEngine` is the recommended native integration boundary. It provides an owned
runtime workflow: register or build navigable regions, create agents, request motion,
apply frame outputs, and inspect routes or diagnostics.

[Coordination](navigation_coordination.md), observed reservation recovery and formation
assignment are exposed by Engine with explicit opt-in configuration. The
[physical execution contract](driven_motion.md) also supports retained models, mixed groups,
route changes and traffic comparison. The [LPA*/flow-field](incremental_routes.md)
and [CBS](multi_agent_planning.md) fine-domain consumers, action forecasts and moving
formations remain tracked in [PLAN-001 and ARCH-001](../tickets.md).

## Configure in one call

The callback form prepares local values and publishes through the existing Engine operation
after the callback returns. No final `.build()`, `.add()` or `.link()` is required.
The callback must only configure its argument; it must not mutate the engine itself.
Exceptions propagate before publication. Native typed failure results and Java exceptions retain
the underlying operation's conventions. Existing direct settings APIs remain usable.

```cpp
#include <rgn/engine/navigation_engine.h>

rgn::NavigationEngine engine;
auto region = engine.ground(geometry, bounds, [](auto& ground) {
    ground.cellSize(.25F).agentRadius(.4F).agentHeight(1.8F).maximumClimb(.4F);
});
auto agent = engine.agent([](auto& agent) {
    agent.radius(.4F).height(1.8F).speed(4.F).acceleration(8.F);
});
```

Java uses the same configuration style and keeps explicit native resource ownership:

```java
var region = engine.geometry().ground(mesh, bounds, ground -> ground
    .cellSize(0.25f).agentRadius(0.4f).agentHeight(1.8f).maximumClimb(0.4f));
try (var agent = engine.agent(a -> a.radius(0.4f).height(1.8f).speed(4f).acceleration(8f))) {
    agent.navigate(start, goal);
    // Feed actual host physics state to the existing update loop.
}
```

| Input | C++ | Java |
| --- | --- | --- |
| Body, motion limits, allowed domains/actions, following | `engine.agent(callback)` | `engine.agent(callback)` |
| Ground raster, traversal and allocation limits | `engine.ground(geometry, bounds, callback)` | `engine.geometry().ground(mesh, bounds, callback)` |
| Persistent Ground | `engine.groundStream(geometry, bounds, callback, streaming)` | `engine.geometry().groundStream(mesh, bounds, callback)`; `setup.streaming(config)` |
| Arbitrary surfaces | `engine.surface(geometry, callback)` | `engine.geometry().surface(mesh, callback)` |
| Navigation volumes | `engine.volume(geometry, bounds, callback)` | `engine.geometry().volume(mesh, bounds, callback)` |
| Manual connection | `engine.connect(from, to, callback)` | `engine.connect(from, to, callback)` |
| Link motion envelope | `link.physics(callback)` | `link.physics(callback)` |

Ground methods require the optional Ground backend. Setup objects start from their existing SDK
defaults; `settings(existingPolicy)` preserves a complete advanced policy before selected overrides.
Agent `.movement(...)` selects following/plan policy. Java publishes immutable records with copied
lists; changing an escaped setup later cannot modify a published agent. C++ callbacks must not
retain references to their temporary setup.

### Per-agent flight permission

Use `engine.agent([](auto& a) { a.flight().speed(4); })` in C++, or
`engine.agent(a -> a.flight().speed(4))` in Java. `flight()` adds the built-in
Volume domain to that agent's existing allow-list and is idempotent. It preserves
Ground and custom permissions. `domains(...)` replaces the allow-list, including
when revoking flight. No terminal builder call is needed.

The direct C++ profile uses `profile.domains.allow(navigation_domains::volume)`;
Java's direct profile uses `withDomains(...)` and `NavigationDomains.VOLUME`.
At the C boundary, `RgnNavigationAgentProfile.domains/domain_count` carry the same
stable domain IDs; no second flight flag or ABI layout change is introduced.

The world must still provide navigable Volume data. Creating it does not grant
flight to other agents, and granting flight does not create takeoff/landing links
or world geometry. Hosts control availability through their registered providers
and transition policies.

### Link physics and world collisions

Link physics configures the traversal model, directions, speed bounds, duration, gravity and
guidance points. It does not create a rigid-body simulator or a world material model.
For a guided connection, supply the host collision snapshot to the native whole-segment check:

```java
long transition = engine.connect(from, to, link -> link
    .at(entry, exit)
    .action("game.ladder")
    .physics(p -> p.motion(NavigationTransitionMotion.GUIDED)
        .maximumSpeed(2f).guidePoints(List.of(entry, exit)))
    .collision(worldCollision, 0.4f));
```

The C++ form uses `.physics([](auto& p) { ...; })`,
`NavigationTransitionMotion::guided` and `NavAction::fromName("game.ladder")`.
The engine callback exposes configuration only; Java's older `links().between(...)` builder
remains available for compatibility and advanced descriptor preparation.

`collision(...)` currently certifies guided rails only. It borrows a `TrajectoryConstraint` for
the synchronous native call; C++ rejects temporary collision objects at compile time, and the
referenced object must outlive `connect`. Reject unknown space, test the complete swept sphere,
and expose a stable collision stamp. World changes still require explicit invalidation.
Without `collision(...)`, the connection is authored data with no collision certification.
Gravity parameters alone do not authorize or execute a jump: grant agent actions and connect the
host executor through the existing action registration, `pendingAction` and `completeAction` APIs.

The configuration adapters do not change the C ABI or implement a second pathfinder.

## Layering contract

The native stack is intentionally organized from product API to algorithms:

```text
host application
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

`modules/rgn-engine/internal` is not another architectural layer. It contains private implementation headers
for the public modules above. It is added to implementation targets as a private include path, is
never installed, and public headers are checked at configure time for internal include leaks.

The facade itself has a private `modules/rgn-engine/internal/rgn/engine` state and a dedicated `rgn_engine`
object module. Lower modules are forbidden from including it. This keeps the dependency direction
strict while the installed product remains the single `RGN::Native` library.

Public C++ headers use `rgn/engine/` and `rgn/planning/`.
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
`rgn_ground_streaming` module. The Ground backend generates geometric portal connections; Engine
owns their graph IDs and publication. Ground cannot include the multi-domain planner. Writer scopes
require explicit `GraphTransaction::commit()`; abandoning a scope restores the previous graph.
Ground swaps prepared tile/portal metadata only after that commit. Refinement errors preserve the
coarse generation. Live state is available through `NavigationEngine::groundStreamState`, C ABI 1.26
`rgn_navigation_engine_get_ground_stream_state`, and Java `GroundStream.state()`.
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
`awaitingPath` and recalculates from the next observed position, without host-side navigation decisions.

An already engaged physical action is not restarted because of publication or a dirty notification.
Its original landing support is checked before stale-plan recovery. A terminal physical/action
refusal clears any recovery intent queued by an earlier world invalidation: status and subsequent
ordinary updates preserve the failure without dispatching a new request. Later dirty notifications
also preserve terminal refusal or physical interruption; a retained historical route cannot grant
another attempt. An already accepted unpublished request still follows the existing invalidation
and replacement protocol. The host remains responsible for any remaining physical momentum.
A physically valid landing whose route
became stale retains the documented recovery policy. Changes restricted to consumed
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
using namespace rgn;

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
when an integration needs precise RGN Ground policy. A custom backend is registered explicitly
with `registerProvider`.

## Why this shape

Professional navigation products distinguish authoring/build data, query data, agent following,
and host-specific movement. Mercuna exposes octree volumes and high-level navigability/path calls;
Unity exposes surfaces, agents and links; Unreal separates navigation data from path following.
RGN follows those proven boundaries while retaining a single engine facade over ground,
surface and volumetric providers.

The facade does not absorb application-specific behavior. Camera/key synthesis, block collision
collection and physical actions remain in the adapter. The native layer owns geometry-derived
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
