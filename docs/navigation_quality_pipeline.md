# Navigation quality pipeline

This document defines the target architecture for producing compact, smooth and physically
executable routes without exposing backend-specific intermediate data to ordinary integrations.
It is a migration contract: existing modules move behind these boundaries incrementally, with a
green build and replay corpus after every step.

## Five owning packages

| Package | Input | Output | Owns |
|---|---|---|---|
| `world` | host geometry and change events | immutable spatial snapshots | geometry normalization, chunks, spatial indices, obstacles, revisions and dirty bounds |
| `navigation` | world snapshots and agent shape | navigable domain data | Ground tiles, Surface graphs, SVO volumes, LODs, automatic links, regions and portals |
| `planning` | domain data and one query policy | corridor and semantic transitions | search, costs, filters, hierarchy, funnel/string pulling and multi-domain composition |
| `motion` | corridor, transitions and kinematic policy | time/distance-parametrized motion plan | continuous trajectories, speed envelope, look-ahead, steering, avoidance and recovery state |
| `engine` | geometry, agents and destinations | stable public lifecycle | sessions, jobs, cache, streaming, atomic publication, diagnostics and the ABI facade |

Bindings and platform adapters are not a sixth kernel package. `bindings/java` transports the
Engine contract and owns native resources. `platforms/minecraft` captures block geometry, supplies
Minecraft physics, applies key states, controls the camera and renders immutable debug snapshots.
Neither layer may implement generic search, smoothing or progress algorithms.

Backend names such as Recast, Detour or SVO do not define architectural layers. They live below
the package that owns their role, for example `navigation/ground/backend` and
`navigation/volume/storage`.

## Route representations

The Engine publishes four distinct immutable views. Each has one purpose and must never be used as
an accidental substitute for another:

1. `NavigationCorridor`: ordered polygons/portals plus clearance and domain transitions.
2. `GeometricPath`: corner/string-pulled route constrained to that corridor.
3. `MotionPlan`: continuous walk curves and explicit step, jump, fall or domain-transition spans.
4. `MotionCommand`: the current direction, facing, speed and action selected from the motion plan.

Raw raster samples remain diagnostics. A player follower and a normal `medium` renderer consume
`MotionPlan`; they never consume every raster or polygon-crossing sample.

## Quality pipeline

### 1. Corridor canonicalization

- remove consecutive duplicates and zero-net cycles;
- preserve stable portal order and explicit off-mesh endpoints;
- reject non-monotonic or disconnected corridor metadata;
- retain raw-to-canonical index mapping only for diagnostics;
- run a deterministic funnel/string-pull pass per continuous domain span.

Acceptance: no route may contain an `A -> ... -> A` cycle unless an explicit semantic action owns
that cycle.

### 2. Transition-aware motion planning

- split the path at every `STEP_UP`, `STEP_DOWN`, `JUMP`, `FALL` and domain transition;
- fit continuous curves only inside walkable corridor clearance;
- generate jumps from the host-supplied ballistic envelope and keep exact takeoff/landing anchors;
- derive arc length, tangent, curvature and a braking/speed envelope;
- reduce tangents locally when validation fails, falling back to a straight valid span rather than
  invalidating the complete route.

The current volume-only `NavigationTrajectory` becomes a generic motion facility backed by a
`TrajectoryConstraint` contract. SVO raycasts, Ground corridor clearance and Surface projection
are implementations of that contract, not separate trajectory algorithms.

Acceptance: the plan is continuous inside a movement mode, discontinuities occur only at explicit
actions, every sample remains in its corridor and repeated builds are bitwise deterministic.

### 3. Engine-owned plan lifecycle

- `navigate` atomically publishes corridor, geometric path and motion plan;
- async queries expose progress without publishing half-built plans;
- local world changes validate affected spans first and repair/replan only the invalid suffix;
- LOD and streamed-region changes preserve route progress through stable portal identities;
- the ABI exposes one opaque motion-plan handle with bulk sample and transition access.

Acceptance: Java and Minecraft provide geometry, physics and current state only. They never rebuild
or reinterpret native route topology.

### 4. Host execution

- Minecraft compiles native semantic transitions against its current attributes;
- route progress is projected onto the motion plan by arc length, never copied from an unrelated
  raw-path index;
- movement remains key-driven; camera yaw/pitch only follows a configurable farther look-ahead;
- jump completion is proven from landing position/state before the next action can become active;
- recovery reports include raw, corridor, plan and command indices independently.

Acceptance: no cursor can skip an unreached transition, and frame-rate variation cannot change the
selected route or action sequence.

### 5. Visual contract

| Level | Default content |
|---|---|
| `low` | final motion-plan centerline, goal and active action |
| `medium` | low plus corridor ribbon, transition arcs, speed/curvature colour and active look-ahead |
| `high` | medium plus polygons, portals, rejected links, raw geometric path and build diagnostics |
| `none` | no world rendering |

The corridor is rendered as a translucent ribbon or swept agent footprint, not as overlapping raw
triangles. Jump arcs represent the physical plan. Raw links and rejected candidates are high-only.

## Delivery sequence

1. Finish Ground corridor canonicalization and streamed-region connectivity replay.
2. Generalize trajectory validation behind `TrajectoryConstraint` and add a Ground implementation.
3. Add `MotionPlan` with explicit continuous/action spans and bulk sampling to C++, C ABI and Java.
4. Make Engine build and own the plan automatically for every successful navigation request.
5. Replace Minecraft's local geometric simplifier with thin transition validation and key actuation.
6. Render the plan/corridor contract at low/medium/high and add an engine-neutral visual testbed.
7. Profile each pipeline independently; optimize world ingestion and nav-data construction without
   weakening any quality oracle.

Every delivery adds scenario tests for plains, narrow turns, stairs, diagonal jumps, drops, tree
canopies, overlapping corridors, streamed borders and local world edits. A performance change is
accepted only if the scenario corpus remains identical or improves under an explicitly reviewed
quality metric.
