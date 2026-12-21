---
title: RGN — AI Integration and Repository Map
repository: https://github.com/Melon-Trick/RGN
reviewed_revision: f7ff71f04f13f8501c23cde3dc55557da6550387
language: en
purpose: Navigation, locomotion, steering, coordination and mission integration for AI agents
status: Maintained repository integration reference
---

# RGN — AI Integration and Repository Map

> **Audience:** AI coding agents, LLM-based planners, autonomous NPC controllers, simulation developers and engineers integrating RGN into a host application.
>
> **Core rule:** RGN proposes, validates and coordinates motion. The host owns the real world, physics, actuators and observations. A proposed path, a preferred velocity and an observed physical effect are different things.

The architectural descriptions were reviewed against repository revision [`f7ff71f04`](https://github.com/Melon-Trick/RGN/tree/f7ff71f04f13f8501c23cde3dc55557da6550387). The generated API inventories track the checked-out source. It covers the principal runtime subsystems, their relationships, public C++ header inventory, documented public Java types, C binding families, integration lifecycle, algorithm selection, extension points, diagnostic rules, tests and performance evidence. It is an orientation and integration reference, not a verbatim listing of every declaration or a replacement for the checked-out headers. Always verify signatures against the same revision as the installed SDK.

**Important licensing boundary:** the repository is publicly visible, but new original code under `modules/` is proprietary according to `modules/LICENSE`. Public visibility does not grant permission to use, modify or redistribute that code. Historical and third-party material retains its applicable notices. Obtain the necessary permission before integration or distribution.

## Contents

1. [AI quick reference](#1-ai-quick-reference)
2. [Architecture and data flow](#2-architecture-and-data-flow)
3. [Repository layout](#3-repository-layout)
4. [Shared contracts and resource model](#4-shared-contracts-and-resource-model)
5. [Terrain and world representation](#5-terrain-and-world-representation)
6. [Physical locomotion and movement models](#6-physical-locomotion-and-movement-models)
7. [Planning, navigation and repair](#7-planning-navigation-and-repair)
8. [Regional navigation and streaming](#8-regional-navigation-and-streaming)
9. [Smoothing](#9-smoothing)
10. [Steering and target resolution](#10-steering-and-target-resolution)
11. [Following, orientation and execution](#11-following-orientation-and-execution)
12. [Avoidance and multi-agent coordination](#12-avoidance-and-multi-agent-coordination)
13. [Missions and Robot](#13-missions-and-robot)
14. [Configuration, profiles and extensions](#14-configuration-profiles-and-extensions)
15. [Language bindings and installation](#15-language-bindings-and-installation)
16. [AI integration patterns and tool boundary](#16-ai-integration-patterns-and-tool-boundary)
17. [Failure handling and invariants](#17-failure-handling-and-invariants)
18. [Testing, benchmarks and profiling](#18-testing-benchmarks-and-profiling)
19. [Public API and implementation locator](#19-public-api-and-implementation-locator)
20. [Documented steering intent index (126)](#20-documented-steering-intent-index-126)
21. [Source of truth and known boundaries](#21-source-of-truth-and-known-boundaries)

## 1. AI quick reference

### What RGN is

RGN is a C++20 native framework with Java 25 JNI bindings and a generated C binding product. It connects spatial representation, graph search, physically admissible movement, smoothing, steering, local avoidance, multi-agent coordination, observed execution and optional mission logic. It is host-independent; it does not require the host to be a particular game engine.

Use RGN to plan and execute routes for walking, flying, climbing, swimming or custom locomotion **when the host supplies the corresponding geometry, state, movement capabilities and validation**. A generic model or an intent name is not evidence that a specific host can execute a movement.

### Decide which subsystem to use

| AI request / problem | Use | Do not assume |
|---|---|---|
| Find a route on slopes, floors or bridges | Ground source + physical planning | Navmesh polygon connectivity alone proves the body fits |
| Move freely in 3D | Sparse Volume + physical planning | A free voxel certifies the complete body sweep |
| Walk, take off, fly, land | Mixed Ground/Volume composition and explicit transfer ports | Arbitrary domain changes are implicit |
| Plan a jump, dash, lift or custom traversal | Selected movement model, canonical endpoints, legal duration, validation | A steering recipe creates a new physical capability |
| Search a custom graph without physical execution | Search registry / raw query | Raw graph edges are executable movements |
| Navigate a large or partially loaded world | Regional route, refinement, geometry cache and streaming | Every region must be fully resident or that a regional path is an admitted local plan |
| Choose the best of several destinations | Destination ranking and host-supplied candidates | Ranking automatically discovers tactical cover or visibility |
| Share destination information across agents | Destination field/table | Shared guide means shared movement authority |
| Improve a prepared path | Smoothing registry and permissions | Smoothing may erase a jump, transfer or fixed event |
| Follow, pursue, orbit or face a target | Steering primitive/recipe/program and realization | Velocity preference is a command |
| Follow a path naturally | Path following, optional adaptive look-ahead and oriented following | A look-ahead target can cross a protected boundary |
| Avoid a nearby moving agent | Neighbor snapshot, ORCA and phase validation | ORCA alone guarantees collision-free arbitrary motion |
| Coordinate a narrow passage | Schedule, replay, holding movements and permits | Local avoidance solves global coordination or deadlocks |
| Handle changed terrain | Revisions and incremental repair, or a fresh source | Remeshed state IDs are automatically stable |
| Run a delivery/patrol/behavior lifecycle | Mission state machine and optionally Robot | RGN supplies a high-level AI policy or perception automatically |
| Stop a moving body | Execution interruption, host application, observed receipt | Canceling search or destroying an owner stops the body |

### Minimal AI integration checklist

- Identify host, SDK language/version, body and current observation.
- Define the coordinate frame, units, gravity, body shape/reference point, contact semantics and valid movement capabilities.
- Choose Ground, Volume, mixed, declared or regional representation.
- Provide conservative geometry and physical validation callbacks; keep snapshots coherent and versioned.
- Build a movement catalogue; explicitly select allowed movements in a profile.
- Choose search, cost objective, resource limits and optional steering/smoothing/avoidance.
- Open a plan or session; advance within the original work grant; inspect the report.
- If ready, inspect the prepared sequence and admit execution through the actual public API.
- Apply each issued command exactly once through the host; settle with a correlated observed receipt.
- Repair, interrupt or resume only under the documented ownership and revision contracts.

**Recommended first reading:** [C++ guide](cpp/README.md) or [Java guide](java/README.md), followed by the corresponding world, navigation and control guides.

## 2. Architecture and data flow

The following is a conceptual responsibility map, not a class inheritance diagram. Some stages can be used independently; the host selects which optional services to compose.

```mermaid
flowchart TD
  AI[AI / application intent] --> M[Optional mission / Robot]
  AI --> Q[Agent request]
  M --> Q
  H[Host world, geometry, physics, observations] --> W[Ground / Volume / declared sources]
  H --> C[Movement catalogue and physical model]
  P[Configuration and resolved profile] --> Q
  W --> G[Canonical states and directed movement proposals]
  C --> G
  Q --> R{Regional route required?}
  R -->|yes| RG[Regional anchor search and streaming]
  RG --> G
  R -->|no| G
  G --> S[Physical search and preparation]
  S --> SM[Optional smoothing]
  SM --> E[Plan or session execution authority]
  H --> F[Following / steering / orientation]
  E --> F
  F --> A[Optional avoidance and coordination]
  A --> V[Current-world phase validation]
  V --> E
  E --> CMD[Correlated movement command]
  CMD --> H
  H --> REC[Observed execution receipt]
  REC --> E
  E --> X[Arrival, confirmed stop, recovery or repair]
  X --> Q
  X --> M
```

### Distinctions the AI must preserve

| Layer | Produces | Does not establish |
|---|---|---|
| Spatial geometry | Traversable polygon/cell geometry, coverage, frames | Whole-body motion feasibility |
| Regional route | Abstract route through anchors/ports | Physical path across all regions |
| Movement source | Candidate transitions and states | A transition has passed validation |
| Physical search | Search labels and prepared feasible movements for its snapshot | The current live world is still compatible |
| Smoothing | A revised, physically checked sequence under permission | Authorization to apply an effect |
| Steering | Translational/angular preference, role output | A host command or a new movement capability |
| Avoidance | Velocity constraints and phase separation checks | Global collision freedom without assumptions |
| Execution | Commands with authority and sequence identity | Actual motion until receipt reconciliation |
| Mission | Goal/action selection, state, events and orders | An applied physical action until confirmed |

The central semantic chain is: **proposal → physical preparation → admission → command → observation/receipt → settlement**. Never collapse these stages when building an AI abstraction.

## 3. Repository layout

The runtime products are the C++ kernel and its C and Java bindings. The `test/` tree contains fixtures and retained integration material; development tools live under `tools/`.

```text
Melon-Trick/RGN/
├── README.md                         # Product overview and language guides
├── objectif.md                      # Current implementation task
├── third_party.md                   # Licensing and source provenance
├── LICENSE                          # Historical root license; see modules/LICENSE
├── docs/
│   ├── cpp/                         # Public C++ guides
│   ├── java/                        # Public Java guides
│   ├── evidence/                    # Measured evidence, archives and FlameGraphs
│   └── RGN_AI_MAPPING.md            # AI integration and repository map
├── dsl/                             # Shared contracts, examples and conformance
│   ├── cpp/include/rgn/dsl/         # C++ façade over RGN::Kernel
│   ├── cpp/src/                     # Native adaptation
│   └── java/src/main/java/rgn/dsl/  # Java façade, packaged with the bindings
├── modules/
│   ├── LICENSE                      # Rights on new original module code
│   ├── cmake/                        # Shared native build helpers
│   ├── rgn-kernel/
│   │   ├── include/rgn/             # Native API and extension contracts
│   │   ├── src/                     # Native implementations
│   │   ├── tests/                   # Native contract tests and drivers
│   │   └── CMakeLists.txt
│   ├── rgn-c-bindings/              # Generated C ABI and adapters
│   │   ├── src/                     # Handwritten transport/ownership code
│   │   └── tests/
│   └── rgn-java-bindings/
│       ├── src/main/java/rgn/       # Public Java facade plus internals
│       ├── src/main/cpp/            # JNI adaptation and native owners
│       ├── src/generated/           # Versioned generated binding families
│       └── build.gradle.kts
├── test/                            # Fixtures, retained legacy evidence, integrations
├── tools/
│   ├── studio/                      # Development host, UI, simulation and profiling
│   ├── test/                        # Test scopes, parity, qualification helpers
│   ├── profiling/                   # FlameGraph and analysis bootstrap/lock
│   ├── visualization/               # Offline evidence renderers
│   ├── bindings/                    # C/JNI generation and export checks
│   ├── docs/                        # API inventory generation
│   ├── ground/                      # Recast adaptation tool
│   ├── scene/                       # Scene tooling
│   └── lint/                        # Development checks
├── gradle/                          # Build conventions and wrapper
├── build.gradle.kts
└── settings.gradle.kts
```

Native `src/` domains: `world`, `movement`, `planning`, `navigation`, `motion`, `mission`, `support`. Public API headers follow the same domain organization. The runtime kernel does not depend on Studio. Do not copy test fixtures or UI/host-specific physics into the runtime integration by accident.

The old engine was retired during the November 2026 refoundation. `test/benchmarks/reports/` includes retained historical evidence; it must not be used as if it were the current product. The current native contracts and `docs/evidence/` are the primary performance evidence, with additional qualification documents archived in Git.

## 4. Shared contracts and resource model

### Frames, geometry and state

- Establish consistent units for position, time, velocity, acceleration, angular quantities and gravity before opening requests. RGN does not infer a game's scale.
- `Vec3`, `Aabb`, `Triangle`, cardinal/rigid rotations and frame placement are native geometry building blocks. Java uses `Vec3`, `Bounds`, `Triangle`, `Rotation`, `PlacementRotation`.
- Ground uses an explicit origin and one of six cardinal up directions. Preserve actual elevation and support IDs in 2.5D. A projected horizontal metric is not a license to discard vertical state.
- `MovementState` (Java `State`) contains position, velocity, optional support and opaque host state. Two states at the same position can have different legal successors. Body identity and pose/rotation observations belong to the relevant request or observation contract.
- `SourceRevision` (Java `Revision`) combines identity and revision. Distinguish source, world, model, observation, profile, guide, population, permission and output revisions; do not reuse an old revision for changed content.
- Use stable canonical state IDs where repair is required. If topology is rebuilt without a reliable mapping, create a fresh source identity and plan.

### Bounded work and memory

| Contract | Meaning | Integration rule |
|---|---|---|
| `WorkBudget` | Accumulated work credits for one attempt | Advance slices do not replenish the original grant |
| `WorkContext` | Borrowed work and memory access | Consume the provided grant; do not retain the context after the call |
| `QuotaResource` | Tracks allocations made through the PMR resource | Respect separate limits and keep upstream resource alive |
| `shared_resource_allocator.h` | Support for shared allocator-backed ownership | Preserve resource lifetimes through dependent objects |
| Stage limits | Search states, work, candidate count, scratch, output and residence | Choose explicit bounded settings per owner/stage |
| Host callbacks | Geometry, model, validation, decision work | Respect reported coverage and supplied work; no hidden retry or reentrant calls |

PMR byte counts are not process RSS. Work credits are not milliseconds. Keep measurements of native memory, JVM allocation, host callbacks and CPU time distinct. A failed quota is a refusal to complete under the current grant, not proof of no route.

### Ownership and concurrency

Share immutable geometry, catalogues, definitions and resolved configurations where supported. Keep per-agent requests, search/session state, observations and execution authority isolated. A borrowed `std::span` does not extend its owner's lifetime. Java native owners must be closed in dependency order, on the owning thread and after outstanding effects have been settled. Do not reenter an active native owner from one of its callbacks. Only use concurrency explicitly supported by the selected API (for example the regional streaming executor); do not infer general thread safety.

**Code:** `include/rgn/support/{source_revision,work_budget,work_context,quota_resource,interval_arithmetic,shared_resource_allocator}.h`; `include/rgn/world/geometry.h`; `include/rgn/movement/movement.h`.

## 5. Terrain and world representation

### 5.1 Ground — surface navigation

Use for floors, ramps, stairs, bridges, layered terrain and applications where a body generally needs support. Inputs are oriented triangles, local bounds, up axis, body height/radius, climb/slope, cell size/height and region/contour policy. An imported topology is also supported through `importGroundMesh`.

`RecastGroundBuilder::build` uses a private adapted subset of Recast Navigation v1.6.0. The generation sequence includes heightfield rasterization, walkable classification, low-obstacle/ledge/headroom filtering, compact heightfield, erosion, distance field, regions, contours and polygon mesh. The `recast/` backend is not an exposed Detour runtime. The retained upstream sources explicitly exclude Detour and several other upstream components; RGN has its own planning and locomotion layers.

| Layer | Entry point | Purpose |
|---|---|---|
| Frame/settings | `GroundFrame`, `GroundSettings` | Local geometry and traversability configuration |
| Build/import | `RecastGroundBuilder`, `importGroundMesh` | Create polygon topology, or consume host topology |
| Geometric queries | `GroundMesh`, `GroundSearchSpace` | Spatial/topological access and raw polygon graph search |
| Canonical states | `GroundStateSampler` | Map candidates to physically meaningful states with support |
| Movement source | `GroundMovementSource`, `buildGroundMovementSource` | Enumerate directed proposals using states, models and durations |
| Shared sampling | `buildGroundSampleSet`, `buildGroundMovementView` | Reuse immutable sample sets and an index; keep per-agent anchors |
| Host planning | `NavigationBuilder::ground`; Java `GroundNavigation`, `GroundHost`, `GroundPlanner` | Build physical navigation proposals |

The Ground movement source uses a spatial proposal index to prune candidates by reachable distance; it does not materialize every possible edge. Nearby samples are still proposals: `MovementSearchSpace` must validate actual transitions. Keep distinct support IDs for overlapping floors and physically feasible inter-floor movements. A valid navmesh is a useful candidate representation, not a complete collision or locomotion oracle.

**Source paths:** `src/world/ground/{recast_builder,import,frame,settings}.cpp`, `src/planning/movement/ground_source.cpp`, `src/planning/search/ground_space.cpp` under `modules/rgn-kernel/`.

### 5.2 Sparse Volume — free-space navigation

Use for flight, swimming/free-space motion or a 3D occupied/free/partially unknown spatial domain. `VolumeGeometry` classifies axis-aligned boxes. `SparseVolumeBuilder` represents the domain through an adaptive octree-like hierarchy. Homogeneous areas can stay coarse; mixed areas refine within the specified depth, cell, work and memory limits. Unknown data is not automatically free.

`VolumeSearchSpace` supplies geometric connectivity; `VolumeMovementSource` resolves canonical states and generates physical proposals. Free leaves can represent multiple velocity/host-state variants. The implementation uses face-sharing connectivity between free leaves for the geometric graph and explicit anchors/ports; it does not retain a state or edge cache for every cell. Physical models and body validation remain required.

The any-angle shortcut protocol supports Theta* and Lazy Theta* when the source has the required cell ID bounds and shortcut representation. A visible centerline is only a geometric filter; every accepted physical shortcut must still satisfy the movement model and host body validation.

| C++ | Java | Role |
|---|---|---|
| `VolumeGeometry`, `Volume`, `SparseVolumeBuilder` | `VolumeGeometry`, `VolumeProvider` | Geometry classification and representation |
| `VolumeSearchSpace` | Raw `SearchSpace` or Volume-backed navigation | Geometric connectivity |
| `VolumeMovementVariant`, `buildVolumeMovementSource` | Volume variants and `VolumeHost` | Physical states, candidates and validation |
| `NavigationBuilder::volume` | `VolumeNavigation`, `VolumePlanner`, `VolumeRequest` | Physical route planning |

**Source paths:** `src/world/volume/sparse_volume.cpp`, `src/planning/search/volume_space.cpp`, `src/planning/movement/{volume_source,volume_shortcut}.cpp`.

### 5.3 Mixed domains and declared movement sources

Use `NavigationSourceComposition` and `NavigationSourceTransfer` to combine Ground and Volume in a common frame. Declare placements, canonical port states, selected movement keys and allowed durations. `JoinedMovementSource` composes state/action namespaces and directed links. A floor–air–roof journey can have Ground start and goal while traversing Volume. Protect transfer boundaries from smoothing and validate departure, clearance and landing.

For authored portals, lifts or a simulator's own state graph, use a declared/custom movement source with explicit canonical states, directed transitions, models and durations. Java offers `MovementSource` and `NavigationSourceComposition`. `MixedNavigation` offers a two-transfer DSL (`groundSource`, `groundMovements`, `volumeMovements`, `through`) and `NavigationContext` can handle more general compositions.

**Do not conflate** Recast build regions, Volume cells, regional streaming regions and a steering target region. They are distinct concepts, even if a host uses related data for them.

**Source paths:** `src/planning/movement/{joined_source,declared_source}.cpp`, `src/navigation/source_preparation.cpp`; `include/rgn/navigation/{source_composition,domain}.h`.

## 6. Physical locomotion and movement models

RGN models locomotion as directed transitions between physical states. Each movement request identifies the initial state, terminal state, body and duration, with a selected model. A candidate has a predicted program, cost, contact policy and revision binding. Movement generation, dynamic feasibility and cost are separate choices.

### Movement representation

| Type | Responsibility |
|---|---|
| `MovementModel` | Predict, sample and bound a trajectory according to the host's model |
| `MovementBuilder`, `MovementDescription` | Define a generic cubic movement with kinematic, cost and contact settings |
| `SampledMovement` | Use sampled trajectories with valid timestamps and conservative interval bounds |
| `MovementCatalogueBuilder` | Register versioned movement descriptions and generation parameters by key |
| `MovementWorld` | Provide gravity, current revision and body/trajectory validation |
| `MovementTrajectory` | Scoped access to trajectory samples and conservative bounds |
| `MovementCandidate` | Proposed physically modeled motion with source/model revision |
| `MovementSequence` / prepared phases | Ordered physically prepared movements with continuity and preserved events |
| `MovementEngagement` | Information about an actually engaged movement and its ownership |

Java corresponding entry points include `CubicMovement`, `SampledMovement`, `HostMovementModel`, `MovementModel`, `MovementWorld`, `MovementValidator`, `MovementPhase`, `MovementTrajectory`, `PreparedMovement` and `MovementCatalogue`.

### Contact and metric choices

| C++ | Java | Use |
|---|---|---|
| `MovementMetric::spatial` | `MovementMetric.SPATIAL` | Full spatial metric |
| `MovementMetric::gravityPlane` | `MovementMetric.GRAVITY_PLANE` | Metric projected perpendicular to gravity; state retains height |
| `MovementContact::continuousSupport` | `Contact.CONTINUOUS_SUPPORT` | Support required through the movement |
| `MovementContact::endpointSupport` | `Contact.ENDPOINT_SUPPORT` | Endpoint support according to policy |
| `MovementContact::takeoffAndLanding` | `Contact.TAKEOFF_AND_LANDING` | Explicit takeoff, intervening movement and landing |
| `EndpointSupport::any/required/forbidden` | `EndpointSupport.ANY/REQUIRED/FORBIDDEN` | Endpoint contact policy |

### Preparation lifecycle

`prepareMovement` performs the common prediction and validation gate. The native implementation verifies finite values and duration, model/world revisions, program and contact validity, initial and terminal samples and velocities, host states and support compatibility, enclosure consistency and the host's whole-movement validation. It does not publish an accepted candidate when those contracts fail.

The generic cubic implementation constructs Bézier controls in a local origin from endpoint positions, velocities, velocity changes and duration. It samples position, velocity and acceleration and supplies conservative interval bounds. A host must still validate the complete physical body (including orientation, supports and intermediate configurations), not just the reference point. Custom models may represent jumps, dashes, climbing, swimming or flight as appropriate to the host's actual dynamics; RGN does not provide universal game-specific actuator logic for those actions.

### Host implementation checklist

1. Declare available actions and legal durations, generation range and required states.
2. Supply consistent gravity, kinematics and valid contact/endpoint policies.
3. Predict a trajectory and provide correct samples and conservative bounds over arbitrary requested subintervals.
4. Validate the swept body, orientation and relevant support/contact conditions; refine ambiguous bounds only within the given grant.
5. Return explicit refusal or missing coverage if validation cannot finish; never fabricate a `wholeMovement` proof.
6. Assign a finite nonnegative model cost; use a different objective only through the supported route objective interface.
7. Update revisions when inputs or capabilities change. Keep model lifetimes valid through prepared sequences and execution.

**Code:** `src/movement/{preparation,cubic_motion,sampled_movement,catalogue,declaration,sequence,engagement,sampling}.cpp`; `src/movement/algorithms/{anchor_boundary,endpoint_trajectory}.cpp`; `include/rgn/movement/`.

## 7. Planning, navigation and repair

### 7.1 Raw graph search versus physical navigation

`SearchSpace` supplies a versioned graph, evaluation, expansion, incoming edges (where required) and coverage. `SearchRegistry` selects a native or registered custom strategy; `SearchQuery` advances and reports under bounded work. Raw queries are useful for abstract decisions and topology. For locomotion, use `MovementSearchSpace`: its validating sink runs `prepareMovement` on candidate transitions, distinguishes ordinary physical refusals from terminal resource/revision faults and projects admissible arcs for the search objective.

`NavigationBuilder` assembles sources, models, world, settings and strategy. `NavigationContext` shares reusable inputs, and `NavigationProfileBuilder` resolves profile configuration. `AgentPlanRequest` is per-body and per-attempt. `NavigationPlan` owns a static planning attempt; `NavigationSession` supports incremental repair while retaining the execution lifecycle. Inspect `NavigationReport` and prepared phases only when ready; do not treat a report with `planning` as an executable result.

### 7.2 Algorithm selection

| Strategy | C++ selector | Java selector / documented key | Appropriate use / requirements |
|---|---|---|---|
| Dijkstra | `searchAlgorithms::dijkstra` | `SearchStrategy.DIJKSTRA`, `rgn.dijkstra` | Baseline; finite nonnegative costs, no heuristic needed |
| A* | `searchAlgorithms::aStar` | `SearchStrategy.A_STAR`, `rgn.astar` | Single destination with admissible lower bound; zero is safe when no tighter bound exists |
| Theta* | `searchAlgorithms::thetaStar` | `rgn.thetastar` | Volume with validated directed shortcut protocol; eager shortcut checks |
| Lazy Theta* | `searchAlgorithms::lazyThetaStar` | `rgn.lazythetastar` | Eligible Volume when shortcut validation is expensive; deferred confirmation |
| LPA* | `searchAlgorithms::lpaStar` | `IncrementalStrategy.LPA_STAR` | Repeated graph edits with stable canonical IDs |
| D* Lite | `searchAlgorithms::dStarLite` | `IncrementalStrategy.D_STAR_LITE` | Goal-directed repair while costs or start change |
| D* | `searchAlgorithms::dStar` | `IncrementalStrategy.D_STAR` | Distinct incremental propagation strategy under revision contract |

All relevant costs and heuristics must be finite and nonnegative. The kernel compares exact sums of supplied binary floating-point costs, rounds for reporting and applies deterministic tie rules. An admissible heuristic refers to the actual objective, not automatically Euclidean distance. If the host can supply zero-cost actions, a geometric distance heuristic may be invalid. Any-angle quality is relative to the discretized source, allowed shortcuts and cost model; it is not a continuous global optimality guarantee.

### 7.3 Route objective, destinations and coverage

| Feature | Native API | Java API | Meaning |
|---|---|---|---|
| Fastest | `MovementRouteMode::fastest` | `CorridorPreference.fastest()` | Minimize prepared phase durations |
| Clearance | `MovementRouteMode::clearance` | `CorridorPreference.clearance(margin)` | Penalize missing desired clearance; requires conservative host clearance data |
| Balanced | `MovementRouteMode::balanced` | `CorridorPreference.balanced(margin, weight)` | Duration plus weighted clearance penalty |
| Custom cost | `MovementRouteObjective` | `CorridorObjective` | Deterministic nonnegative host score on admissible motions |
| Multiple goals | `AgentPlanRequest::rank` | `AgentPlanRequest.rank` | Rank supplied destination candidates under one grant |
| Shared destination information | `destination_field.h`, `destination_ranking.h` | `DestinationField`, `DestinationTable`, `DestinationRanking` | Reuse versioned destination data; keep separate plan/authority per agent |
| Partial route | Configured partial-route policy | `PartialRoutePolicy` | End at a validated holding state when the selected policy permits the coverage/topology cause |

Keep the route objective separate from the published movement model cost. Clearance preferences cannot substitute for physical validation. Do not invent a tactical scene-analysis API: an AI may compute candidate cover, visibility, line-of-sight or utility through the host and then use RGN ranking, but ranking only evaluates the supplied candidates and objectives.

### 7.4 Static plan lifecycle (documented C++ shape)

```cpp
// Illustrative fragment from the documented API. All names in capitals or
// host variables must be supplied by the integrator. Not a complete program.
auto result = context.agent(body)
    .usingProfile(profile)
    .in(currentWorld)
    .from(initial)
    .goal(destination)
    .open(requestRevision, attemptWork, memory);
// Check the returned plan and problem before calling methods.
// plan->advance(maximumExpansions) until the report is ready or terminal.
// Inspect plan->prepared(); then optionally smooth and admit execution.
```

The full buildable example is in [`docs/cpp/getting-started/README.md`](cpp/getting-started/README.md). It uses an empty Volume and point body to demonstrate the API, not a production collision implementation.

### 7.5 Repair lifecycle

1. Detect a changed host input; publish a new source/planning/world revision according to the relevant contract.
2. Provide a compatible versioned change set using `SearchChangeSetBuilder` (Java `SearchChanges`, `NavigationSession.Change` as applicable). Include every affected canonical state or a conservative superset, with stable IDs.
3. Run the configured incremental repair in bounded slices. Inspect outcome and commit status; preserve the distinction between an uncommitted proposal and a published repaired sequence.
4. Check the actual current observation and live-world validity before admitting a new phase.
5. If IDs cannot be mapped, or the source/strategy cannot repair the change, open a fresh source and attempt with an explicit grant.
6. If motion is already engaged, reconcile the active command and obtain a confirmed stop or eligible continuation before handing authority to a new plan.

**Code:** `src/planning/search/detail/best_first.cpp`, `src/planning/search/algorithms/`, `src/planning/incremental/`, `src/planning/movement/{graph,space,route_preferences}.cpp`, `src/navigation/{navigation,session,context,partial_route,destination_selection,source_preparation}.cpp` and `src/navigation/path_preparation.h`.

## 8. Regional navigation and streaming

Regional navigation is a separate scale of planning. The regional topology is a compact anchor graph with stable region/port IDs, directed transitions, placements and geometry revisions. The local physical representation is loaded/refined only as needed. Do not confuse this graph with Recast's internal watershed regions.

```mermaid
flowchart LR
  T[Declared regional topology] --> S[RegionalRouteSearch]
  S --> R[RegionalRouteRefinement]
  G[Geometry provider / builder] --> C[RegionalGeometryCache]
  C --> R
  R --> W[RegionalMovementWindow]
  W --> P[Local physical plan]
  P --> E[Observed execution]
  E --> F[Observed frontier]
  F --> ST[Streaming observation / prefetch]
  ST --> C
  F --> N[Stage one compatible successor]
  N --> E
  F --> X[Missing / stale / invalid detail]
  X --> Q[Wait or confirmed stop; repair / resume]
  Q --> S
```

| Component | Responsibility |
|---|---|
| `RegionalRouteTopology` | Region/anchor graph and directed port connectivity |
| `RegionalRouteSearch` | Run an abstract route query and retain its bounded path |
| `RegionalRouteRefinement` | Refine a selected regional step into a local physical plan |
| `RegionalMovementWindow` | Compose one or adjacent regional movement sources and endpoints |
| `RegionalMovementProvider` | Supply movement-capable regional detail |
| `RegionalGeometryCache`, `RegionalGeometryLease` | Share versioned Ground/Volume geometry, track residence and leases |
| `RegionalGeometryStreaming` | Collect demands, deduplicate active tasks, publish completions and schedule work under frame limits |
| `RegionalRouteRepair` | Exclude physically invalidated regional edges and refresh topology |
| Execution regional frontier and staging | Hold current authority, stage compatible successor and validate handoff |

Java public entry points: `RegionalWorld`, `RegionalRoute`, `RegionalRefinement`, `RegionalRefinementInput`, `RegionalMovementReference`, `RegionalGeometry`, `RegionalStreaming`, and `MovementExecution.stageRegional(...)` where eligible.

### Integration rules

- Maintain stable topology identifiers, port state, placements and independent geometry revision keys. A regional route does not prove that local detail currently exists.
- Refine the starting window with the selected profile, legal movement duration and current source revisions.
- Supply an explicit executor and per-frame work/task/completion/residence limits to streaming. Use observations to anticipate the next window; do not implicitly load the entire world.
- Preserve geometry leases while current or staged execution still depends on them. Cache eviction must not invalidate borrowed/leased geometry.
- Stage a successor only if the combined residence budget permits both windows and the handoff contract matches.
- At the observed frontier, check the exact port, revisions, ownership and any required permit. If the body deviates, renew only an eligible permit or interrupt.
- Missing or stale detail must not become fabricated free space. Retain valid commitments, stop safely when needed and resume toward the original goal from a confirmed state.
- Keep topology repair, geometry construction, physical preparation and execution timing separate in telemetry.

**Code:** `src/planning/movement/{regional_route,regional_route_search,regional_window,regional_geometry,regional_geometry_cache,regional_geometry_provider,regional_geometry_streaming}.cpp`; `src/navigation/regional_route.cpp`; `src/navigation/execution.cpp`. See both language coordination guides.

## 9. Smoothing

A smoothing pass proposes changes to a prepared sequence under permissions tied to the exact input revision. It uses the common model, trajectory, contact, cost and quota checks; an accepted trial is not an implicit authorization to apply effects. Smoothing can be invoked on a plan or session; configure ordered chains through the profile. Rebind permissions after repair.

| C++ `smoothingAlgorithms::` selector | Purpose / boundary |
|---|---|
| `greedyShortcut` | Attempt shortcuts over a bounded phase window; model must accept the proposed motion |
| `catmullRom` | Local interpolation of knots/tangents; check margins and intermediate poses |
| `gradientDescent` | Bounded projected/fidelity regularization with explicit displacement/iteration settings |
| `naturalCubic` | Physical-time cubic spline with continuous acceleration under tolerance; needs attested cubic reference |
| `cubicBSpline` | Local-support uniform cubic B-spline; preserve endpoints and revalidate model connections |
| `groundFunnel` | Tighten a traced planar Ground corridor through portals; limited by support/level changes, ambiguous passages and mesh bounds |
| `adaptiveOptimal` | Compare eligible shortcut and suffix costs; fewer phases break ties, bounded trials |
| `adaptiveComfort` | Use natural cubic if configured, otherwise cubic B-spline |
| `adaptiveBalanced` | Aligned window: shortcut; turning window: configured projected gradient or B-spline |

Use `SmoothingRegistry`, `SmoothingPass`, `SmoothingPermissions` (native), `PlanSmoothing.Input`, `SmoothingRegistry`, `SmoothingPass` (Java). Preserve explicit transfer ports, movement/action events, fixed boundary indices, authorized models and reshape rights. A refused trial may keep the existing window; a failed resource contract can prevent transaction publication. Do not equate "smoothing ran" with "sequence changed". Adaptive modes are opt-in: `.mode()` selects optimal; comfortable and balanced are alternative modes. Verify exact enum names in language-specific sources.

Ground Funnel specifically traces existing phases within the same supported planar Ground level and attempts physically validated reshaping. It is not a universal funnel over arbitrary 3D jumps. The smoothing strategy chain order matters; later passes may change an earlier straight segment.

**Code:** `src/motion/smoothing/registry.cpp`, `src/motion/smoothing/algorithms/`, `src/motion/smoothing/detail/ground_corridor.cpp`, `include/rgn/motion/smoothing.h`, `include/rgn/navigation/detail/smoothing_permissions.h`.

## 10. Steering and target resolution

Steering computes a preferred translation, facing, drive or other role from bounded observations. The output must go through realization and physical admission before the host may move a body. A steering primitive is not a navigation graph, a high-level decision or a locomotion ability.

### 10.1 Native primitive selectors

The names below are documented C++ constants under `rgn::steeringAlgorithms`. Java uses its own `Steering`/`SteeringAlgorithm` types and registry keys. Do not mechanically turn intent labels into registry keys; look up the documented Java key or the registry implementation.

| Role | Primitives |
|---|---|
| Linear | `stop`, `seek`, `arrive`, `flee`, `matchVelocity`, `pursue`, `evade`, `intercept`, `leadTarget`, `rendezvous`, `spring`, `orbit`, `ellipticOrbit` |
| Radial | `elasticFollow`, `maintainRange`, `maintainBand` |
| Tangential | `strafe` |
| Normal | `maintainPlane` |
| Drive | `moveDirection`, `moveVelocity`, `accelerate`, `matchAcceleration`, `brake` |
| Passive drive | `coast` |
| Facing | `faceTarget`, `faceVelocity`, `lookAhead`, `matchAttitude`, `alignOrientation`, `matchAngularVelocity` |

Select suitable role settings: maximum speed/acceleration, arrival/slowing radii, response interval, horizon, distance band, target pose and axis constraints. `arrive`, for example, requests zero velocity inside the arrival radius and linearly reduces preferred speed inside the slowing radius; a physical stop still requires observed execution.

### 10.2 Composition modes

| Composition | API | Intended use |
|---|---|---|
| Single primitive | Registry/evaluation | One already-resolved target and role |
| Weighted contributions | Steering terms/composition | Compatible preferences; keep bounded weights |
| Recipe | `SteeringRecipeBuilder`, Java `SteeringRecipe.builder` | Combine distinct roles: radial, tangential, translation, facing, normal or drive where legal |
| Guarded program | `SteeringProgramBuilder`, `SteeringGuard`, Java `SteeringProgram` | Ordered context-dependent recipes with optional fallback |
| Adaptive following | Path-following settings/profile | Derive look-ahead from speed/curvature and guide constraints |
| Steering phase realization | `steering_execution.h`, Java `SteeringPhase` | Convert preference into a physical phase, subject to model and world |

Use the registry's declared role compatibility and validators. Missing guard data must remain distinct from false. A lower-priority branch must not silently override an unresolved higher-priority guard when the contract prevents it.

```cpp
// Documented fragment; supply limits, work, memory and a registry.
rgn::SteeringRecipeBuilder recipeBuilder(recipeLimits, setupWork, memory);
auto built = recipeBuilder
    .linear(rgn::steeringAlgorithms::arrive)
    .facing(rgn::steeringAlgorithms::lookAhead)
    .build(steeringRegistry);
```

```java
// Documented fragment; verify build status before configuring the profile.
var built = SteeringRecipe.builder(recipeLimits)
    .linear("rgn.arrive")
    .facing("rgn.look-ahead")
    .build();
```

### 10.3 Guided services and target resolution

| Capability | Native header / implementation | Java surface | Integration notes |
|---|---|---|---|
| Vector/destination fields | `steering_field.h`; `vector_field`, `flow_field`, `surface_flow` | `FieldSteering`, `DestinationField` | Validate field coverage, frame and revisions; project onto surface when intended |
| Surface and terrain following | `surface_steering.h`; `follow_surface`, `terrain_follow`, `climb_direction` | `FieldSteering` and relevant documented modes | Provide coherent surface plane and axes; terrain clearance converted according to normal alignment |
| Corridor / lane | `steering_section.h`; `corridor_follow`, `lane_follow`, `lane_center` | `SectionSteering` | Supply declared section geometry, guide and width |
| Side and passing | `passing_side.h`; `keep_side`, `passing_side` | `SideSteering` | Test a lateral preference with current geometry and validation |
| Queue / yield | `queue.h`, `yield.h`; `queue`, `yield` | `QueueSteering`, `YieldSteering` | Observed predecessor/order, holding area, clearance/release and actual stop |
| Overtake / merge | `traffic_steering.h`; `overtake`, `merge` | `TrafficSteering` | Observed lane/gap/traffic state; validate movement |
| Formation / flock | `formation.h`, `flock.h`; formation and flock algorithms | `Flock`, `SteeringTargets` and documented modes | Versioned population, slots, assignment, cohesion/alignment/separation |
| Target selection | `steering.h`; `select_region_target`, `select_random_point`, `select_trail_target`, `wander`, target frame | `SteeringTargets` | Resolve host candidates, offsets, relative pose, trail or sampled targets before steering |

Example: the native region-target resolver returns the current position when already inside; otherwise it selects the nearest supplied candidate with deterministic coordinate tie-breaking. It does not generate geometry, project a point, discover tactical cover or perform a new route search. Terrain following is a local surface/clearance correction, not the Ground builder.

### 10.4 AI behavior examples

- **Circle strafe:** combine `maintainRange` (radial), `strafe` (tangential) and `faceTarget` (facing); use a coherent target frame and validate the realized motion.
- **Pursuit:** use a fresh bounded target observation with `pursue`/`intercept`/`rendezvous` as appropriate; plan a route when obstacles require one.
- **Patrol:** mission or host supplies waypoints and dwell/transition logic, RGN handles planning/following/arrival. A patrol intent is not a new native search algorithm.
- **Terrain-clearance following:** supply the current surface sample and elevation axis, minimum alignment and clearance; reject incompatible axes; combine with appropriate lateral preference and locomotion.
- **Independent facing:** use a separate target/pose revision rather than assuming facing equals movement velocity.

See the complete 126-intent index in section 20. The upstream catalogue classifies entries as Native, Recipe or Host intent; this distinction is critical for AI code generation.

**Code:** `src/motion/steering/{registry,recipe,program,guard_builder,selection,target_frame}.cpp`, `src/motion/steering/algorithms/`, `src/navigation/steering_execution.cpp`.

## 11. Following, orientation and execution

### 11.1 Path following and steering realization

`PathFollowingBuilder` uses a prepared guide and a permitted set of models, weights and editable phases. It derives a target using a bounded forward scan, then evaluates steering and tries candidate physical phases. It preserves protected boundaries and phase events. With optional adaptive look-ahead, the desired guide distance is:

```text
lookAhead = clamp(observedSpeed * lookAheadTime, minimumDistance, maximumDistance)
```

A local corner estimate reduces preferred speed under a lateral acceleration limit. This is a preference based on adjacent chords, not proof of continuous curvature or clearance. The physical trial still checks the model, contacts, phase cost, live world and avoidance constraints. An explicit trial budget and candidate weights bound the search; do not assume hidden retries.

`PathFacingTarget::translation` uses the motion target for facing. `independent` requires an independent observed target and pose. Java has `OrientedFollowing` and `ProfileFollowing`. For player-style input, use direct projection or choose [selectPlanarDrive in C++](cpp/control/planar-drive.md) and [PlanarControls.drive in Java](java/control/planar-drive.md) to compare constrained controls using observed motion and confirmed effects. The host validates and applies the controls and observes the results.

### 11.2 Execution authority protocol

A ready plan transfers its proposal to an execution owner through `execution(revision)` (C++) or `plan.admit(executionRevision)` (Java). Sessions manage their own admission. The exact overload and dependent lifetimes vary; read `navigation.h`/`execution.h` or Java facade before coding.

| Concept | Native | Java |
|---|---|---|
| Current physical observation | `MovementObservation` | `Observation` |
| Authority owner | `MovementExecution` | `MovementExecution` |
| Command proposal | `ExecutionProposal`, `MovementCommand` | `execution.propose(...)` result / command |
| Correlated host result | `ExecutionReceipt` | Receipt consumed by `acknowledge` |
| Reporting | `ExecutionReport`, `ExecutionUpdate` | Execution report/update |
| Confirmed arrival / stop | `arrival()`, `stopped()` | Inspect corresponding execution outcomes |
| Regional continuation | `RegionalExecutionFrontier`, `stageRegional` | Regional execution staging and frontier methods |

Command kinds include `begin`, `advance`, `transition`, `retarget` and `interrupt`. A command refers to an execution identity, sequence and observation/phase context; the host must not apply it twice. Receipts must refer to that command and the actual observed effect. `applied` means the effect was observed; `declined` means it was confirmed not applied as requested; `unknown` is unresolved and must be reconciled. Wrong or duplicate receipt identities do not establish success. Do not transfer the body's authority while the previous command is unresolved. Destruction or search cancellation is not a stop proof.

```mermaid
stateDiagram-v2
  [*] --> Planning
  Planning --> Prepared: ready report
  Prepared --> Admitted: validate and acquire authority
  Admitted --> Pending: propose command
  Pending --> Admitted: observed applied / continuation
  Pending --> Unresolved: unknown or invalid receipt
  Unresolved --> Pending: reconcile same outstanding command
  Pending --> Stopped: observed interrupt / stop
  Pending --> Arrived: observed terminal arrival
  Admitted --> Pending: interruption or eligible recovery
  Stopped --> Planning: new request or confirmed continuation
```

This is a conceptual protocol diagram, not a literal enumeration of `ExecutionPhase` values. Handle actual status and authority fields separately.

### 11.3 Host tick pattern (Java API shape)

```java
// Host pseudocode around real RGN calls; applyAndObserve is YOUR adapter.
var next = execution.propose(observation, stepSeconds);
if (next.command().isPresent()) {
    var command = next.command().orElseThrow();
    var receipt = host.applyAndObserve(command);
    var updated = execution.acknowledge(receipt);
    // Inspect updated.phase(), updated.authority(), updated.issue().
}
```

Do not invent a receipt when the host only knows that a command was sent. The control loop may be asynchronous on the application side, but the AI must preserve the identity and pending state until observation resolves it. For a pending advance, documented Java `samplePending(sequence, currentSource, maximumWork)` can expose references; inspect status and use the exact pending sequence.

### 11.4 Recovery

- Small eligible deviation: propose a bounded rejoin; validate the candidate under configured tolerances and permissions.
- Large deviation, invalid guide or incompatible model: interrupt; obtain a confirmed stop before opening new authority.
- Stale observation/world: reconcile and use configured stop, wait or replan policy.
- Unknown receipt: reconcile the same outstanding effect and owner; do not start a second execution.
- Partial-route endpoint: confirm holding state and continue toward original goal only when the required coverage is available.
- In-phase rejoin/retarget requires explicit support and permissions; do not edit the active trajectory in place.

**Code:** `src/navigation/{execution,path_following,oriented_following,steering_execution,stop_origin}.cpp`, `src/navigation/algorithms/{waypoint_cursor,guide_recovery,phase_retarget,coordinated_start}.cpp`, `src/navigation/detail/{phase_world,steering_world,phase_avoidance}.h` and `phase_avoidance.cpp`.

## 12. Avoidance and multi-agent coordination

### 12.1 Local avoidance

Use `AvoidancePopulation`, bounded neighborhood queries and `AvoidancePhaseInput` in C++. Java uses `NeighborSnapshot`, `NeighborIndex`, `AvoidanceSnapshot` and the relevant avoiding proposal overload (e.g. `proposeAvoiding`). Provide conservative body envelopes, observed velocities, fresh common frame/revisions, participation, execution commitments and a bounded prediction horizon. A custom neighbor index must cover the required region or report incomplete coverage. Non-cooperative agents must be modeled according to their real uncertainty/commitments.

The native ORCA-style implementation constructs pairwise relative-velocity constraints, including reciprocal versus full responsibility where eligible, and projects a preferred velocity subject to reach/speed and neighbor constraints. BVH-based neighbor lookup is provided. A continuous trajectory clearance check verifies the prepared phase; ORCA projection alone does not establish collision freedom under arbitrary acceleration or changing observations. Avoidance is integrated during phase preparation, not by overwriting an already authorized trajectory.

**Code:** `src/motion/avoidance/algorithms/{bvh_neighbors,orca,trajectory_clearance}.cpp`, `src/motion/avoidance/{neighborhood,orca_population}.cpp`, `src/motion/avoidance/detail/velocity_projection.cpp`, `src/navigation/detail/phase_avoidance.cpp`.

### 12.2 Group admission and permits

Group starts/stops, separation proofs, coordination permits and protection bind to the bodies, observed revisions, phase trajectory, interval, current world and commitments. A permit is only valid for its declared conditions; a changed observation or peer movement can invalidate it. If any participant has already applied a command, reconcile it rather than pretending an unsuccessful group operation had no effect.

C++: `motion/coordination.h`, `navigation/coordination.h`, `navigation/coordination_permit.h`, `navigation/coordination_replay.h`; Java: `GroupStart`, `GroupStop`, `PhaseCoordination`, `SeparationProof`, `PermitProtection`, `Contingency`.

### 12.3 Scheduling shared passages

The coordination scheduler searches over progress along routes supplied by the application. Each slot can hold, advance a member, or advance a supported group. Provide valid holding movements for waiting bodies, a conservative world for moving and holding bodies and external commitments. Bound state count, simultaneous subgroup choices, horizon and work. A schedule is a proposal, not a command; use existing authorities and advance replay after receipts settle. If no schedule is found within the grant, distinguish resource exhaustion from a proved graph exhaustion; revise routes, waiting locations or horizon as appropriate.

**Example:** For two agents facing each other at a narrow doorway, use local avoidance in open space but schedule the doorway with a validated holding location and permit. Release the next agent after observing the first agent clear the passage. Do not infer this release from predicted time alone.

**Code:** `src/planning/search/coordination_schedule.cpp`, `src/navigation/{coordination_permit,coordination_replay}.cpp`, `src/navigation/algorithms/coordinated_start.cpp`.

## 13. Missions and Robot

The mission layer selects what to do; movement execution confirms what actually happened. It can be used without navigation, or connected through `Robot`.

| Subsystem | Native | Java |
|---|---|---|
| Three-valued conditions | `ConditionBuilder`, `condition.h` | `MissionCondition` |
| Ordered decisions | `DecisionBuilder`, `decision.h` | `MissionDecision` |
| Shared machine definition | `StateMachineBuilder`, `StateMachine` | `StateMachine` |
| Per-instance mission state | `MissionInstance` | `MissionInstance`, `MissionFact`, `MissionEvent`, `MissionValue`, `MissionStatistics` |
| Hierarchy / submachines | `state_machine.h`, `submachine.h` | `MissionSubmachine` |
| Actions, orders and resources | `MissionActionBuilder`, `action.h` | `MissionAction`, `MissionActionPlan`, `MissionActionRun` |
| Integration with navigation | `RobotBuilder`, `Robot`, `RobotHost` | `Robot.builder`, `Robot`, `RobotHost` |
| Single destination | [RobotBuilder::navigateTo and RobotJourney](cpp/missions/journey.md) | [Robot.builder(...).navigateTo and RobotJourney](java/missions/journey.md) |
| Offline journey verification | [RobotTraceWriter and RobotReplay](cpp/missions/replay.md) | [RobotTrace and Robot.Builder.replayTo](java/missions/replay.md) |
| One destination across streamed regions | [RobotBuilder::regional](cpp/missions/regional.md) | [Robot.Builder.regional and RobotRegional](java/missions/regional.md) |

Conditions support `all`, `any`, `negate`, `exclusiveOr`, `exactlyOne`, and host predicate `test`. Results can be true, false or unknown; a callback may also refuse under its work/validity contract. Decisions support ordered `ifThen`, `elseIf`, `otherwise`, `onUnknown`. Unknown is not false.

State machines support typed facts and event payloads (unit, boolean, integer, real), transitions with guards/priorities/writes, hierarchical states, default child, shallow/deep history, state-owned timers and typed submachine ports. Advance on the monotonic mission clock in nanoseconds. Do not mix that clock with movement durations or assume a wall-clock conversion without checking host conventions.

Action plans support `sequence`, `parallel`, `invoke`, declared inputs/outputs and exclusive resources. Navigation and direct/manual movement of the same body must share the same exclusive movement resource. Orders have tickets and receipts; admission, acceptance, completion, failure and cancellation are distinct. Cancellation requests a stop and awaits its receipt.

`Robot` combines a mission instance, navigation context, profile, host and designated navigation action IDs. The host resolves orders into navigation requests (`resolveNavigation` and where supported `resolveFollowing`). In the host loop, advance the mission, poll actions, handle `proposeMovement` / `receiveMovement` and `nextAction` / `receiveAction`. Keep action tickets separate from movement command identities. Do not mark a movement action successful until arrival or the required stop is confirmed.

```cpp
// Fragment of the documented Robot builder. Host objects and grants required.
auto result = rgn::RobotBuilder(owner, body)
    .mission(mission)
    .usingProfile(profile)
    .in(navigation)
    .host(robotHost)
    .navigationActions(navigationActionIds, movementResource)
    .open(robotLimits, openContext);
```

**Code:** `src/mission/` (including `robot.cpp`, `robot_navigation.cpp`, algorithms and shared details); public `include/rgn/mission/`.

## 14. Configuration, profiles and extensions

Use one common configuration with explicit per-profile differences. The movement catalogue makes models available; each profile selects a permitted subset and generation parameters. Publishing a new catalogue entry does not automatically grant the ability to all agents.

### Configuration ownership

| Scope | Role | Typical native API |
|---|---|---|
| Common | Shared defaults, limits, allowed sections and policies | `NavigationConfigurationBuilder` |
| Profile | Versioned selection and overrides of movement, routing, smoothing, steering, following, execution | `NavigationProfileBuilder`, resolved `NavigationConfiguration`/profile |
| Request | Per-body start, goal, world, permitted overrides, grant | `AgentPlanRequest` |
| Context | Captured reusable geometry, registries, providers and configuration | `NavigationContext` |
| Plan/session | Per-attempt search, result, repair and eventual authority | `NavigationPlan`, `NavigationSession` |

Resolve effective settings and inspect provenance/refusals before publishing the profile. A missing override inherits existing settings; an explicit zero has its declared meaning. Do not add a movement capability through an unauthorized request override. New snapshots are used for changed profiles; existing live owners must be handled through the documented update/interruption lifecycle.

Example native profile subchain, directly reflecting the public guide:

```cpp
builder.routing()
    .domains(rgn::NavigationRoutingDomains::ground)
    .search(rgn::searchAlgorithms::aStar, SEARCH_LIMITS)
    .repair(rgn::searchAlgorithms::dStarLite, REPAIR_LIMITS, REPAIR_REVISION)
    .end()
    .smoothing(SMOOTHING_PARAMETERS)
    .then(rgn::smoothingAlgorithms::groundFunnel)
    .end();
auto profileBuild = builder.build(RESOLUTION_LIMITS, setupWork, memory);
```

This is a fragment; the integrator must supply a correctly initialized builder and real settings/registries. It does not imply D* Lite can repair a remeshed source with unstable IDs.

### Extension map

| Extend | Implement / register | Must preserve |
|---|---|---|
| Geometry representation | `GroundStateSampler`, imported Ground, `VolumeGeometry`, custom `MovementSource`/`SearchSpace` | Canonical identity, coverage, frames and revisions |
| New locomotion ability | `MovementModel` / sampled model and catalogue entry | Prediction, samples, conservative bounds, legal duration, contacts and physical validation |
| Search strategy | `SearchRegistry` factory / `IncrementalSearchRegistry` | Work, memory, stable identities, cost semantics, coverage and reporting |
| Custom corridor cost | `MovementRouteObjective` / Java `CorridorObjective` | Nonnegative deterministic scores on admissible motions |
| Custom smoothing | `SmoothingRegistry`, scoped `SmoothingPass` | Input revisions, permitted models, fixed boundaries, verified physical results |
| Custom steering | `SteeringRegistry::add`, registered keys, roles and validators | Bounded observations, role contract and normal realization |
| Regional detail | `RegionalMovementProvider`, geometry provider/builder and executor | Keys, revisions, leases, residence, cancellation and publication |
| Neighbor index | Neighbor query/index interface | Conservative coverage or explicit refusal, freshness and bounded work |
| Mission logic | Host predicates, event definitions, typed action and Robot host callbacks | Three-valued logic, tickets, resource conflicts and settlement |

**AI rule:** prefer an existing public extension interface over modifying the native core, copying an algorithm into Java or creating a second execution authority. When an extension is truly missing, identify the responsible owner/contract and matching tests before proposing a change.

## 15. Language bindings and installation

### C++20 native SDK

Source: `modules/rgn-kernel/`; CMake target: `rgn_kernel`; installed imported target: `RGN::Kernel`. Requires CMake 3.23 or later and a matching compiler/toolchain, build configuration and architecture. The official example uses Ninja:

```sh
cmake -S modules/rgn-kernel -B build/sdk-native -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build/sdk-native --target rgn_kernel --parallel
cmake --install build/sdk-native --prefix build/sdk-install
```

Consumer CMake:

```cmake
find_package(RGNKernel CONFIG REQUIRED)
target_link_libraries(my_application PRIVATE RGN::Kernel)
```

Set `CMAKE_PREFIX_PATH` to the SDK installation or `RGNKernel_DIR` to the directory containing `RGNKernelConfig.cmake`. Gradle also provides `:rgn-kernel:buildProduct` and `:rgn-kernel:installNative` with `-Prgn.installPrefix=<directory>`. See the exact current guide for runtime library deployment and platform-specific details.

### Java 25 JNI SDK

Source: `modules/rgn-java-bindings/src/main/java/rgn/`; native binding implementations: `src/main/cpp/`; native library target: `rgn_java`. Public Java facade calls the native kernel; avoid duplicating native algorithms in Java. The documented Gradle coordinates are:

```kotlin
plugins { application }
java { toolchain.languageVersion.set(JavaLanguageVersion.of(25)) }
repositories { maven { url = uri("https://dev.vriege.fr/maven/") } }
dependencies { implementation("dev.vriege.rgn:rgn-java-bindings:1.0.0") }
application {
    mainClass.set("MyApplication")
    applicationDefaultJvmArgs = listOf("--enable-native-access=ALL-UNNAMED")
}
```

The repository guide documents `RgnRuntime.loadBundled(...)` or an explicit native image. Confirm actual artifact availability, architecture and licensing before installing. Maven Local is another documented route: build/package matching artifacts using `:rgn-java-bindings:packageBinding`, collect platform package folders, then publish with the explicit bundled platform list, e.g.:

```sh
./gradlew :rgn-java-bindings:testBundledBinding :rgn-java-bindings:publishToMavenLocal -Prgn.bindingPlatforms=windows-x64,linux-x64
```

Use native owner lifetime rules and try-with-resources where supported. The documented direct-JNI public facade, raw generated bindings and internal packages are not interchangeable. `rgn.internal.*` is not a stable public application API. Normal consumers do not need to regenerate bindings or install Clang/SWIG; the checked-in generated families are verified during development.

### C binding product

Source: `modules/rgn-c-bindings/`. CMake target `rgn_c_bindings`; exported target `RGN::CBindings`, package `RGNCBindings`. It is a distinct generated C ABI product linked to `RGN::Kernel`, not a guarantee of full native/Java feature parity. `CMakeLists.txt` declares the generated installed header families under `include/rgn/`. The inventory below follows that build declaration.

<!-- BEGIN GENERATED C ABI INVENTORY -->
```text
changes.h  search.h  execution.h  volume.h  ground.h  session.h
```
<!-- END GENERATED C ABI INVENTORY -->

These headers are build-generated, so their absence from a source-tree `include/` directory is expected. Generators are `tools/bindings/{changes,search,execution,volume,ground,session}_c.py`, with shared codecs and export verification. Source owners include `changes.cpp`, `search.cpp`, `execution.cpp`, `movement_world.cpp`, `movement_model.cpp`, `volume.cpp`, `ground.cpp`, `ground_sampler.cpp`, `session.cpp`, `session_composition.cpp`, `session_guide.cpp`, `profile.cpp`. Inspect installed generated headers and the actual ABI/export manifest before creating a foreign-language binding; never invent C symbols or assume every C++ type is exported.

### Platform qualification

The native-platform workflow defines Windows, Linux and macOS targets for x64 and ARM64. Archived qualification covers targeted Windows/Linux x64 cases. Verify the applicable release artifact and actual results of the native-platform workflow before deployment; a configured runner is not evidence that the SDK passed qualification on that target.

### AI language selection

Use C++ for native embedding or extending native algorithms; Java for documented Java host integrations; C only for the ABI families actually generated and installed. An AI in Python, JavaScript or another environment needs a deliberate host adapter/FFI or service; no native Python, Node.js or MCP server is asserted by this map. The LLM itself should issue goals and policies to an adapter, not be placed in the real-time physics tick.

## 16. AI integration patterns and tool boundary

This section proposes a host-side adapter for AI agents. RGN currently provides a native kernel, fluent C++ and Java APIs and selected C ABI families. The adapter described here is an integration design. Its tool names, requests, responses and operation states are illustrative.

The AI selects goals and policies. The host resolves capabilities, perception and application-specific decisions, then uses the existing RGN DSL and execution owners to plan, validate and drive movement. Long-lived behaviors can use an existing `Robot` with a mission state machine.

```mermaid
flowchart TD
  AI[AI goal and policy] --> Adapter[Host intent adapter]
  Adapter --> Runtime[Host operation runtime]
  Runtime --> DSL[RGN profile, navigation and Robot APIs]
  DSL --> Authority[RGN execution authority]
  Authority --> Host[Host actuation and observation]
  Host --> Authority
  Authority --> Runtime
  Runtime --> Adapter
  Adapter --> AI
```

### 16.1 Suggested high-level tools

Expose a small, typed interface based on the capabilities the host actually supports. All tool names in this section belong to the proposed adapter.

| Suggested tool | Inputs | Outputs / responsibilities |
|---|---|---|
| `rgn.describe_capabilities` | Optional body or profile selector | SDK revision, available profiles, domains, supported movements, strategies and limits |
| `rgn.observe` | Body ID, optional operation ID and observation categories | Versioned body state, world coverage, operation progress, current authority and observed results |
| `rgn.navigate` | Body ID, eligible profile, goal, objective, observation revision, request ID and authorized grant | Operation ID; the host opens and advances the physical request, smooths, admits and follows under its configured policy |
| `rgn.follow` | Body ID, target reference, eligible profile, following/steering policy, observation revision, request ID and authorized grant | Operation ID; the host resolves fresh targets, chooses a valid guide or local steering intent and maintains the existing execution lifecycle |
| `rgn.stop` | Operation or body ID, reason and request ID | Stop request status and eventual observed stop or unresolved effect |
| `rgn.executeMission` | Body ID, approved mission definition ID, typed inputs, request ID and authorized grant | Mission operation ID; the host runs `Robot` or `MissionInstance`, routes action orders and settles actual effects |

Optional tools such as `rgn.query_destinations`, `rgn.inspect_plan` and `rgn.diagnostics` can expose bounded candidate ranking and inspection to agents that need them. Use the existing destination services and reports. The host operation runtime manages planning slices, smoothing permissions, live admission, regional streaming, avoidance, repair, recovery, command/receipt reconciliation and resource accounting. Advanced integrators can still use the corresponding native or Java DSL directly.

### 16.2 Example external request and response shape

Illustrative JSON for the proposed `rgn.navigate` operation. Use opaque string identifiers at the AI boundary to preserve 64-bit IDs, and validate their mappings before invoking native APIs.

```json
{
  "request_id": "navigate-agent-42-108",
  "body_id": "agent-42",
  "profile_id": "ground-and-flight",
  "observation_revision": { "identity": "body-42-observation", "revision": "108" },
  "goal": { "domain": "ground", "position": [12.0, 3.0, 8.0], "frame_id": "world" },
  "objective": "balanced",
  "grant_id": "host-approved-request-20"
}
```

```json
{
  "operation_id": "operation-87",
  "status": "planning",
  "stage": "physical_search",
  "authority_acquired": false,
  "physical_effect_observed": false,
  "diagnostics": {
    "source_revision": "opaque-version-token",
    "work_consumed": 400,
    "memory_bytes_accounted": 8192
  }
}
```

An accepted request creates or returns an operation. The adapter should deduplicate retries by request ID and reject a conflicting payload for the same ID. The host validates body ownership, eligible profiles, observations, grants and permissions before opening native owners. Conflicting requests for one body follow the existing interruption and settlement protocol. Retain the native status and refusal details when translating them into tool responses.

Values are examples only. Use actual host-defined limits, capabilities, revisions and observations. Distinguish accepted, planning, moving, stopping, arrived, stopped, refused and unresolved operation states. Treat arrival and stop as confirmed only after the corresponding physical observation has been reconciled. The AI may observe progress asynchronously while the host maintains its normal tick loop.

### 16.3 AI decision policy and host operation lifecycle

The AI reads capabilities and observations, selects an authorized intent, submits a request and observes the operation. It can revise its goal or request a stop when circumstances change. For recurring or reactive decisions, use an approved mission definition with typed conditions, events and actions.

The host operation runtime follows this lifecycle using the documented RGN owners and SDK methods:

```text
validate intent, observations, authority and remaining grant
resolve existing outstanding effects before acquiring conflicting authority
open a bounded physical plan or an eligible local steering program
advance planning and optional smoothing within the original work grant
admit against current geometry, physics and observations
on each host tick: propose, apply once, observe, settle the matching receipt
on eligible deviations or world changes: repair/rejoin under configured policy
on interruption: request stop and reconcile the observed effect
publish operation status and confirmed terminal outcome
```

Implement these transitions using the existing plan, session, execution and mission contracts. Keep pending command identities alive across asynchronous receipts and use the owning thread for JNI calls. Bound per-operation work, memory, retained diagnostics, observations and time spent in the host loop. Only the authoritative host supplies physical receipts. The adapter must preserve native grants and physical validation even when the AI retries or changes a goal.

### 16.4 Integration scenarios

| Scenario | Composition |
|---|---|
| Ground NPC moves around obstacles | Ground source + walk model with continuous support + A* + optional Funnel + bounded following + execution |
| Flying agent navigates warehouse | Sparse Volume + flight model + A*/Theta*/Lazy Theta* comparison + optional physical smoothing + pose-aware body validation |
| Agent walks to ledge, flies and lands | Mixed source + explicit outbound/inbound ports + selected flight/transfer models + protected smoothing boundaries + observed handoff |
| Moving-target pursuit | Host fresh target observation + pursuit/lead/rendezvous preference + planning where obstacles require it + live realization |
| Large streamed world | Regional topology + cache/provider + streaming executor + local plan + staged successor and observed frontier |
| Group traverses narrow corridor | Per-agent routes + local avoidance in open areas + schedule/replay + holding motions + coordinated permits |
| Dynamic obstruction | Versioned graph edit + LPA*/D* Lite/D* session repair or fresh source + reconcile active motion |
| Patrol or delivery workflow | Mission conditions/events/actions + Robot + shared movement resource + confirmed action completion |
| Tactical destination selection | Host computes candidate visibility/cover/utility + RGN destination ranking + physical plan; do not invent built-in tactical perception |

## 17. Failure handling and invariants

| Native / Java symptom | What it means | AI response |
|---|---|---|
| `noPath` / `NO_PATH` | Known declared graph exhausted | Inspect state generation, supports, allowed models/durations and goal; not a claim about all conceivable continuous motion |
| `missingData` / `MISSING_DATA` | Incomplete coverage or unavailable required data | Request permitted data, refresh observations or use a legal partial route |
| `workLimit` / `WORK_LIMIT` | Attempt exhausted its work grant | Inspect expensive stage; stop or start a new authorized attempt; no hidden budget renewal |
| `memoryLimit` / `MEMORY_LIMIT` | A tracked memory quota failed | Identify owner/stage, reduce scope or request an explicit allowed limit change |
| `stale` / `STALE` | Revisions/observations are incompatible | Reconcile source/world/model/guide/profile/population; repair or restart |
| `unsupported` / `UNSUPPORTED` | Capability, source, permissions or coverage contract not supported | Select a supported configuration; do not bypass the contract |
| Physical refusal / collision | A candidate did not pass model or body checks | Inspect bounds, contact, acceleration, duration, clearance, endpoint state; choose another legal candidate |
| Unresolved command / authority | Effect not yet reconciled | Preserve command identity; obtain actual receipt; do not create a second owner |
| `WRONG_THREAD` / `REENTRANT` | Java native-owner thread or active-callback contract violated | Dispatch on owner thread; eliminate reentrancy |
| Allocation failure / callback failure | Native or host infrastructure could not complete | Preserve existing valid state, inspect diagnostics, correct host/resource failure before retry |

Statuses are examples from the public guides, not a single unified enum. Read the correct subsystem report (`SearchStatus`, `MovementStatus`, `NavigationReport`, execution, mission, Java `Status`, etc.) rather than assuming one global state machine.

### Non-negotiable invariants for an AI integrator

1. Do not fabricate geometry, supports, world coverage, revision compatibility or collision proofs.
2. Do not treat unknown or missing information as false, free space, zero cost or success.
3. Do not use a capability not selected in the resolved profile or permitted by request policy.
4. Do not use a steering velocity as an actuator command without realization/admission.
5. Do not skip whole-body validation because endpoints or the centerline are clear.
6. Do not smooth across a protected transfer, support change, explicit action or committed event without authorized semantics.
7. Do not silently renew work or expand memory quotas inside an attempt; do not hide retries.
8. Do not substitute time prediction for an observed command receipt, arrival or stop.
9. Do not transfer ownership while a prior effect remains unresolved; apply a command at most once.
10. Do not repair through unstable canonical IDs without the required mapping/source contract.
11. Do not close borrowed resources or Java/native owners while dependent operations remain active.
12. Do not describe a proposed adapter, recipe label or historical component as a current native API.
13. Do not claim real-time performance, collision freedom or safety certification outside the validated assumptions and measured corpus.
14. Do not edit generated bindings or vendor code as a first resort; follow the source/generator and provenance contracts.
15. Respect the product license and any host authorization before using or distributing the implementation.

## 18. Testing, benchmarks and profiling

### 18.1 Where to validate

- `modules/rgn-kernel/tests/`: native unit/contract scenarios, physical oracles, resource and numerical tests, executable benchmark drivers.
- `modules/rgn-java-bindings/build.gradle.kts` and binding contract sources: public JNI owner, resource, behavior, thread, export and parity tests. Use `-Xcheck:jni` where documented.
- `modules/rgn-c-bindings/tests/`: generated C ABI contracts and export verification.
- `tools/studio/`: development application for visualizing terrain, routes, forces, steering, mixed navigation and coordination. It is not the kernel.
- `tools/test/DEVELOPMENT.md`: authoritative targeted build/test commands for each lot. `tools/test/development.py` scopes structural validation; `mission_parity.py`, `regional_streaming_profile.py`, `native_platform.py` support specific checks.
- `docs/evidence/`: qualification archives, profiles and reproducible evidence by subsystem.
- `test/benchmarks/README.md`: historical benchmark distinction; not a current executable benchmark suite.

### 18.2 Current-generation performance evidence

The following are historical **measurements of the refactored kernel**, not results rerun by this mapping. They come from the archived qualification snapshot `c19ed2c01f8b546a606d94f6ecbe0331541d4b67`, retained as dated qualification evidence. U07 uses Windows x64 Release / GCC 13.1.0 with 21 measured processes after warm-up; process timings include startup. The measured scene sizes and physics must be retained when interpreting results.

| U07 scenario | Ground median / p95 (ms) | Volume median / p95 (ms) |
|---|---:|---:|
| Local following, 16 journeys | 612.14 / 626.56 | 108.06 / 112.13 |
| Long distance, 12 windows | 177.12 / 188.60 | 24.94 / 28.67 |
| Long distance, 32 windows | 464.72 / 484.73 | 47.80 / 53.71 |
| Long distance, 128 windows | 1,855.67 / 1,875.32 | 160.34 / 168.85 |
| Coordination, 3 bodies × 8 passages | 56.26 / 58.10 | 13.96 / 17.98 |
| Coordination, 8 bodies × 8 passages | 117.08 / 122.81 | 19.24 / 21.31 |
| Coordination, 16 bodies × 8 passages | 201.63 / 214.55 | 29.38 / 31.80 |

| Evidence | Measured result / interpretation |
|---|---|
| Long-distance physical PMR peak | Ground 93,896 bytes, Volume 11,960 bytes; stable across 12–128 windows on this corpus (not total process RSS) |
| Abstract route storage | Summary peak 1,696 → 16,640 bytes and retained abstract path 416 → 4,128 bytes from 12 to 128 windows |
| Coordination at 16 bodies | Aggregate PMR peak 455,344 bytes Ground / 323,208 bytes Volume on U07 corpus |
| T65 shared Ground samples | Window bytes 1,955,328 → 10,752 at 16 bodies; aggregate host PMR peak 2,276,000 → 490,312 bytes; shared geometry counted separately |
| Heaptrack, Volume regional 128 windows | Allocation calls 327,792 → 80,098 (−75.6%) after cell path and traversal changes |
| Heaptrack, 16 Volume journeys | 143,250 → 33,618 allocation calls (−76.5%) |
| Heaptrack, LPA* cycle | 106,914 → 13,286 allocation calls (−87.6%) |
| Studio update p95, 600-frame replay | Ground 0.0277 ms, Volume 0.0475 ms, mixed 0.0273 ms; includes post-arrival frames; not a general active-agent frame budget |
| JNI complete report replay | 1.64 µs median / 1.89 µs p95; approximately 60 JVM allocation bytes per full report read; does not include planning |

Any-angle benchmark (same obstacle case, 21 runs after warm-up, Windows Release): A* with greedy smoothing 5.939 ms median and prepared cost 22; Theta* 8.725 ms and cost 6; Lazy Theta* 7.279 ms and cost 6. The model rewards shorter-duration phases; the geometrically shorter path is not automatically the lower physical cost path. This is a useful example of why an AI should choose algorithms by objective and measured workload, not by an algorithm's name.

### 18.3 Profiling and interpretation

Current raw SVG evidence includes `docs/evidence/u07-volume-traversal-cpu.svg` and `docs/evidence/u28-partial-route-cpu.svg`. U07's Volume traversal report identifies inclusive weights for `Tree::visit` (37.0%), `subregion` (11.5%) and `Aabb::center` (2.4%) across four Linux Debug runs; these may overlap. The Ground regional Debug profile attributes 61.5% inclusive weight to physical preparation, 5.5% to Ground construction on the measured corpus. The separate Dungeon construction profile attributes 81.5% to construction, 26.9% to rasterization and 4.1% to polygon mesh. These numbers characterize different scenarios and are not exclusive time partitions.

Use the locked FlameGraph toolchain (`tools/profiling/README.md`, `analysis-tools.lock`), bounded `perf record`/DWARF captures and the documented native/Studio drivers. Use Heaptrack separately for allocation and heap evidence. Compare equivalent Release workloads with repeated, paired runs, warm-up, identical outputs, same host, geometry, body, model, route objective and validation scope. Preserve median/p95, peak resident/tracked bytes, allocation counts, work, candidate/refusal counts and observed arrivals. Do not add nested FlameGraph percentages or infer Release speed from Debug sampling.

Typical documented drivers (locate the compiled executable in the matching configured tree):

```sh
rgn.native-regional-contracts profile ground 128
rgn.native-regional-contracts profile volume 128
rgn.studio-following profile ground 16
rgn.studio-following profile volume 16
rgn.studio-force-regional profile-course ground 16 8
rgn.studio-force-regional profile-course volume 16 8
rgn.studio-coordinated mixed-joint-profile
```

No new runtime writes or profiling collection should occur implicitly. Use explicit development output paths, bounded capture size and retained evidence. See [U07 archived qualification](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#u07-performance-qualification), [native heap profile](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#u07-native-heap-profile), [T65 sharing](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md#studio-ground-shared-samples), [Lazy Theta*](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/navigation.md#lazy-theta-star-volume-plan). There is no equivalent independent cross-engine benchmark in this map; do not claim RGN is globally fastest on this evidence.

## 19. Public API and implementation locator

The C++ and Java inventories are generated from the current source tree, including public generated Java types. They locate headers and top-level public declarations; signatures, nested types and symbol-level ABI details remain in the SDK. Java packages under `rgn.internal` and native detail headers are distinguished from supported extension entry points. All runtime paths below are relative to the repository unless a base is explicitly given.

Regenerate the C++, Java and C inventories after API changes with `python -B tools/docs/update_ai_mapping.py`. Use `python -B tools/docs/update_ai_mapping.py --check` to verify that the committed sections match the source. The structural foundation validation includes this check.

### 19.1 C++ header inventory

The kernel installs headers from `modules/rgn-kernel/include/rgn/`. The optional `rgn::dsl` target adds `dsl/cpp/include/rgn/dsl/`. Include paths are `#include <rgn/<domain>/<file>.h>`. The generated installed header `rgn/version.h` derives from `version.h.in`. Headers in detail directories are transitive implementation dependencies.

<!-- BEGIN GENERATED CPP INVENTORY -->
| Header directory | Installed headers |
|---|---|
| `dsl/` | `result.h`, `runtime.h` |
| `dsl/navigation/` | `trip.h` |
| `mission/` | `action.h`, `condition.h`, `decision.h`, `robot.h`, `robot_regional.h`, `robot_trace.h`, `state_machine.h`, `submachine.h` |
| `motion/` | `avoidance.h`, `coordination.h`, `flock.h`, `formation.h`, `neighbor_validation.h`, `neighborhood.h`, `passing_side.h`, `planar_drive.h`, `queue.h`, `smoothing.h`, `steering.h`, `steering_field.h`, `steering_guard.h`, `steering_program.h`, `steering_recipe.h`, `steering_section.h`, `surface_steering.h`, `traffic_steering.h`, `yield.h` |
| `movement/` | `anchor_boundary.h`, `endpoint_trajectory.h`, `engagement.h`, `movement.h`, `movement_builder.h`, `movement_catalogue.h`, `movement_sequence.h`, `sampled_movement.h`, `trajectory_bounds.h` |
| `navigation/` | `calibration.h`, `configuration.h`, `coordination.h`, `coordination_permit.h`, `coordination_replay.h`, `domain.h`, `execution.h`, `execution_release.h`, `frame.h`, `movement_selection.h`, `navigation.h`, `path_following.h`, `preset.h`, `profile.h`, `regional_route.h`, `source_composition.h`, `steering_configuration.h`, `steering_execution.h`, `waypoint_cursor.h` |
| `navigation/detail/` | `smoothing_permissions.h` |
| `planning/` | `coordination_schedule.h`, `cubic_movement_source.h`, `declared_movement_source.h`, `destination_field.h`, `destination_ranking.h`, `ground_movement.h`, `ground_search.h`, `incremental_search.h`, `joined_movement.h`, `movement_graph.h`, `movement_route.h`, `movement_search.h`, `regional_geometry.h`, `regional_geometry_cache.h`, `regional_geometry_provider.h`, `regional_geometry_streaming.h`, `regional_movement.h`, `regional_route.h`, `regional_route_search.h`, `search.h`, `search_change_page.h`, `search_graph.h`, `search_registry.h`, `search_shortcut.h`, `volume_movement.h`, `volume_search.h` |
| `root` | `version.h` |
| `support/` | `interval_arithmetic.h`, `quota_resource.h`, `shared_resource_allocator.h`, `source_revision.h`, `work_budget.h`, `work_context.h` |
| `world/` | `cardinal_rotation.h`, `geometry.h`, `ground.h`, `planar_controls.h`, `rigid_rotation.h`, `volume.h` |
<!-- END GENERATED CPP INVENTORY -->

### 19.2 Java public type inventory

The Java artifact combines `modules/rgn-java-bindings/src/main/java/rgn/`, generated public types under `src/generated/` and the façade under `dsl/java/src/main/java/rgn/dsl/`. Dots in the package name correspond to directory separators. This inventory covers source-declared public top-level types outside `rgn.internal`.

<!-- BEGIN GENERATED JAVA INVENTORY -->
| Package | Public top-level types |
|---|---|
| `rgn.coordination` | `CoordinationReplay`, `CoordinationSchedule`, `GroupStart`, `GroupStop`, `PermitProtection`, `PhaseCoordination` |
| `rgn.dsl` | `GroundNavigation`, `GroundProfile`, `LocalHost`, `MixedNavigation`, `Result`, `Rgn`, `Trip`, `VolumeNavigation` |
| `rgn.dsl.navigation` | `Frame` |
| `rgn.geometry` | `Bounds`, `GeometryException`, `PlacementRotation`, `Rotation`, `Triangle`, `Vec3` |
| `rgn.geometry.ground` | `GroundFrame`, `GroundMesh` |
| `rgn.geometry.volume` | `VolumeGeometry`, `VolumeProvider` |
| `rgn.mission` | `MissionAction`, `MissionActionPlan`, `MissionActionRun`, `MissionCondition`, `MissionDecision`, `MissionEvent`, `MissionFact`, `MissionInstance`, `MissionStatistics`, `MissionStatus`, `MissionSubmachine`, `MissionValue`, `Robot`, `RobotHost`, `RobotJourney`, `RobotRegional`, `RobotTrace`, `StateMachine` |
| `rgn.motion.avoidance` | `AvoidanceSnapshot`, `AvoidanceTrace`, `Contingency`, `NeighborIndex`, `NeighborSnapshot`, `SeparationProof` |
| `rgn.motion.controls` | `PlanarControls`, `PlanarDrive` |
| `rgn.motion.following` | `OrientedFollowing`, `PathFollowing`, `ProfileFollowing` |
| `rgn.motion.smoothing` | `PlanSmoothing`, `ProfileSmoothing`, `SmoothingMode`, `SmoothingPass`, `SmoothingRegistry` |
| `rgn.motion.steering` | `ProfileSteering`, `Steering`, `SteeringAlgorithm`, `SteeringChoice`, `SteeringGuard`, `SteeringPhase`, `SteeringProgram`, `SteeringRecipe`, `SteeringRegistry`, `SteeringTargets` |
| `rgn.motion.steering.modes` | `FieldSteering`, `Flock`, `QueueSteering`, `SectionSteering`, `SideSteering`, `TrafficSteering`, `YieldSteering` |
| `rgn.movement` | `AnchorValidator`, `Contact`, `CorridorClearance`, `CubicMovement`, `EndpointSupport`, `GravityTransfer`, `HostMovementModel`, `MovementCoverage`, `MovementDescription`, `MovementEngagement`, `MovementMetric`, `MovementModel`, `MovementPhase`, `MovementPoseSampler`, `MovementRefusal`, `MovementStatus`, `MovementTrajectory`, `MovementValidator`, `MovementWorld`, `Observation`, `SampledMovement`, `SampledMovementStep`, `State`, `TrajectoryBounds` |
| `rgn.movement.catalogue` | `MovementCatalogue` |
| `rgn.movement.preparation` | `MovementEndpointQueries`, `MovementPreparation`, `MovementSequenceRequest`, `PreparationLimits`, `PreparationSettings`, `PreparedMovement` |
| `rgn.navigation` | `NavigationFrame`, `NavigationOptions`, `NavigationPlan` |
| `rgn.navigation.configuration` | `ConfigurationIssue`, `MovementRequest`, `NavigationRequest`, `NavigationSections`, `PartialRoutePolicy` |
| `rgn.navigation.context` | `AgentPlanRequest`, `DestinationRanking`, `NavigationContext`, `NavigationSourceComposition` |
| `rgn.navigation.execution` | `MovementCalibration`, `MovementExecution`, `NavigationRecovery`, `NavigationStop`, `ProfileExecution` |
| `rgn.navigation.field` | `DestinationField`, `DestinationTable` |
| `rgn.navigation.ground` | `GroundHost`, `GroundPlanner`, `GroundProfileHandle`, `GroundRequest`, `GroundSampling`, `GroundSamplingProvider`, `GroundSession` |
| `rgn.navigation.mixed` | `MixedPlanner`, `MixedRequest`, `MixedSession` |
| `rgn.navigation.profile` | `NavigationPreset`, `NavigationProfile`, `ProfileComposition` |
| `rgn.navigation.regional` | `RegionalGeometry`, `RegionalMovementReference`, `RegionalRefinement`, `RegionalRefinementInput`, `RegionalRoute`, `RegionalStreaming`, `RegionalWorld` |
| `rgn.navigation.search` | `CorridorObjective`, `CorridorPreference`, `CorridorSelection`, `IncrementalAlgorithm`, `IncrementalQuery`, `IncrementalRegistry`, `IncrementalStrategy`, `ProfileRouting`, `RevisableSearchGraph`, `SampledSearchRequest`, `SearchAlgorithm`, `SearchChanges`, `SearchQuery`, `SearchRegistry`, `SearchSpace`, `SearchStrategy` |
| `rgn.navigation.session` | `NavigationSession` |
| `rgn.navigation.source` | `MovementSource` |
| `rgn.navigation.volume` | `VolumeHost`, `VolumePlanner`, `VolumeRequest` |
| `rgn.runtime` | `RgnRuntime` |
| `rgn.support` | `QueryContext`, `Revision`, `Status` |
<!-- END GENERATED JAVA INVENTORY -->

### 19.3 Native implementation entry map

Base: `modules/rgn-kernel/src/`. This is a subsystem-level locator plus key implementation files, not a listing of every private helper or third-party source.

| Topic | Main implementation paths |
|---|---|
| Geometry and controls | `world/geometry.cpp`, `world/rigid_rotation.cpp`, `world/planar_controls.cpp` |
| Ground build/import | `world/ground/recast_builder.cpp`, `import.cpp`, `frame.cpp`, `settings.cpp`, `recast_context.cpp`, `recast/` |
| Sparse volume | `world/volume/sparse_volume.cpp` |
| Model definition / catalogue | `movement/declaration.cpp`, `movement/catalogue.cpp` |
| Physical preparation and bounds | `movement/preparation.cpp`, `movement/cubic_motion.cpp`, `movement/sampled_movement.cpp`, `movement/sampling.cpp`, `movement/attempt.h`, `movement/detail/validation.h` |
| Sequences and engagement | `movement/sequence.cpp`, `movement/engagement.cpp`, `movement/algorithms/` |
| Physical state and transition sources | `planning/movement/ground_source.cpp`, `volume_source.cpp`, `joined_source.cpp`, `declared_source.cpp`, `graph.cpp`, `space.cpp`, `volume_shortcut.cpp` |
| Physical route cost | `planning/movement/route_preferences.cpp`, `planning/movement/algorithms/{fastest_route_cost,clearance_route_cost,balanced_route_cost}.cpp` |
| Regional planning/detail | `planning/movement/regional_route.cpp`, `regional_route_search.cpp`, `regional_window.cpp`, `regional_geometry.cpp`, `regional_geometry_cache.cpp`, `regional_geometry_provider.cpp`, `regional_geometry_streaming.cpp`, `navigation/regional_route.cpp` |
| Static search | `planning/search/registry.cpp`, `planning/search/detail/best_first.cpp`, `planning/search/algorithms/{dijkstra,a_star,theta_star,lazy_theta_star}.cpp` |
| Ground/Volume geometric search | `planning/search/ground_space.cpp`, `volume_space.cpp` |
| Incremental search | `planning/incremental/registry.cpp`, `planning/incremental/detail/{consistent,session}.h`, `planning/incremental/algorithms/{lpa_star,d_star_lite,d_star}.cpp`, `planning/search/changes.cpp` |
| Destination services | `planning/search/destination_field.cpp`, `destination_ranking.cpp`, `navigation/destination_selection.cpp` |
| Plan/session/context | `navigation/navigation.cpp`, `session.cpp`, `context.cpp`, `path_preparation.h`, `source_preparation.cpp`, `partial_route.cpp` |
| Profiles and movement selection | `navigation/configuration.cpp`, `configuration_capture.cpp`, `profile.cpp`, `profile_composition.cpp`, `movement_configuration.cpp`, `movement_selection.cpp` |
| Smoothing | `motion/smoothing/registry.cpp`, `motion/smoothing/algorithms/`, `motion/smoothing/detail/` |
| Steering | `motion/steering/registry.cpp`, `recipe.cpp`, `program.cpp`, `guard_builder.cpp`, `selection.cpp`, `target_frame.cpp`, `algorithms/`, `detail/` |
| Following and realization | `navigation/path_following.cpp`, `oriented_following.cpp`, `steering_execution.cpp`, `navigation/algorithms/waypoint_cursor.cpp`, `navigation/detail/oriented_following.h` |
| Execution and recovery | `navigation/execution.cpp`, `stop_origin.cpp`, `navigation/algorithms/{guide_recovery,phase_retarget}.cpp`, `navigation/detail/{phase_world,steering_world,stopped_observation}.h`, `navigation/phase_semantics.h` |
| Avoidance | `motion/avoidance/neighborhood.cpp`, `orca_population.cpp`, `motion/avoidance/algorithms/{bvh_neighbors,orca,trajectory_clearance}.cpp`, `motion/avoidance/detail/velocity_projection.cpp`, `navigation/detail/phase_avoidance.cpp` |
| Coordination | `planning/search/coordination_schedule.cpp`, `navigation/coordination_permit.cpp`, `coordination_replay.cpp`, `navigation/algorithms/coordinated_start.cpp` |
| Missions and Robot | `mission/`, `mission/algorithms/`, `mission/detail/`, `mission/robot.cpp`, `mission/robot_navigation.cpp` |
| Support | `support/` and `include/rgn/support/` |

Paths in a grouped table cell may omit the already written directory prefix. Use the actual tree rather than concatenating an abbreviated name at the repository root.

### 19.4 Native contract-test locator

Base: `modules/rgn-kernel/tests/`. These are the top-level `.cpp` contract files in the tree; actual executable targets, test filters and required build configuration are defined in CMake and `tools/test/DEVELOPMENT.md`.

| Domain | Test files |
|---|---|
| Geometry / world | `geometry_tests.cpp`, `ground_tests.cpp`, `ground_import_tests.cpp`, `ground_levels_tests.cpp`, `ground_proposal_tests.cpp`, `recast_backend_tests.cpp`, `volume_tests.cpp`, `volume_search_tests.cpp` |
| Physical movement | `movement_tests.cpp`, `movement_allocation_tests.cpp`, `movement_graph_tests.cpp`, `movement_selection_tests.cpp`, `sampled_movement_tests.cpp`, `compound_body_tests.cpp`, `planar_movement_tests.cpp`, `joined_movement_tests.cpp`, `volume_movement_tests.cpp`, `declared_source_tests.cpp`, `catalogue_tests.cpp`, `phase_tests.cpp`, `phase_policy_tests.cpp` |
| Search / repair | `search_tests.cpp`, `search_change_tests.cpp`, `cost_tests.cpp`, `incremental_tests.cpp`, `dstar_lite_tests.cpp` |
| Navigation / profiles | `navigation_tests.cpp`, `navigation_profile_tests.cpp`, `navigation_session_tests.cpp`, `profile_tests.cpp`, `profile_composition_tests.cpp`, `configuration_capture_tests.cpp`, `journey_tests.cpp` |
| Regional | `long_distance_tests.cpp`, `native_regional_tests.cpp`, `regional_movement_tests.cpp` |
| Smoothing / following | `smoothing_tests.cpp`, `navigation_smoothing_tests.cpp`, `path_following_tests.cpp`, `oriented_following_tests.cpp`, `navigation_following_tests.cpp` |
| Steering | `steering_tests.cpp`, `steering_composition_tests.cpp`, `steering_execution_tests.cpp`, `steering_guard_tests.cpp`, `steering_program_tests.cpp`, `steering_range_tests.cpp`, `steering_realization_tests.cpp`, `steering_recipe_tests.cpp`, `steering_target_tests.cpp`, `navigation_steering_recipe_tests.cpp` |
| Avoidance / coordination | `neighbor_tests.cpp`, `orca_tests.cpp`, `velocity_projection_tests.cpp`, `coordination_group_tests.cpp`, `coordination_permit_tests.cpp` |
| Execution / resources | `execution_tests.cpp`, `sequence_execution_tests.cpp`, `quota_tests.cpp` |
| Missions | `mission_action_tests.cpp`, `mission_condition_tests.cpp`, `mission_hierarchy_tests.cpp`, `mission_state_machine_tests.cpp` |

Test support and package/bindings contracts are in the corresponding subdirectories. Choose a narrow relevant test scope for an implementation change, then run appropriate integration, parity and resource regression tests. Do not claim a test passed unless it was actually executed or explicitly attribute a documented archived result.

### 19.5 Development tool locator

| Area | Source paths |
|---|---|
| Studio application, rendering and presentation | `tools/studio/src/{application,graphics,presentation}/` |
| Studio navigation, physics and scenes | `tools/studio/src/{navigation,simulation,scene}/` |
| Studio test scenarios | `tools/studio/tests/`, `tools/studio/CMakeLists.txt` |
| Binding generation | `tools/bindings/`; `cpp_values.py`, `cpp_callables.py`, `c_values.py`, `common.py`, generated family scripts |
| Export checks | `tools/bindings/{binary_exports,probe_exports,check_jni_exports}.py` |
| Steering catalogue coverage | `tools/test/steering_coverage.csv` |
| Regional streaming profile | `tools/test/regional_streaming_profile.py` |
| Recast backend adaptation | `tools/ground/adapt_recast.py`, backend `manifest.json` and `License.txt` |
| Integration fixtures | `test/fixtures/`, `test/integrations/` |
| Profiling | `tools/profiling/README.md`, `analysis-tools.lock`, platform bootstrap scripts |
| Evidence rendering | `tools/visualization/` |

## 20. Documented steering intent index (126)

The [C++ recipe guide](cpp/control/recipes.md) and [Java recipe guide](java/control/recipes.md) describe 126 uppercase **intent labels**, not 126 independent native registry keys. Native = documented primitive/service; Recipe = composition of services; Host intent = application decision or declared movement before RGN receives a request. Consult the corresponding guide row for the exact composition.

| Family | Native | Recipe | Host intent |
|---|---|---|---|
| Translation and regulation | `STOP`, `SEEK`, `ARRIVE`, `FLEE`, `MATCH_VELOCITY`, `MAINTAIN_RANGE`, `MAINTAIN_BAND`, `MAINTAIN_PLANE`, `BRAKE`, `COAST`, `ACCELERATE`, `MOVE_DIRECTION`, `MOVE_VELOCITY`, `MATCH_ACCELERATION` | `HOLD_RADIUS`, `AVOID_POINT`, `SEEK_REGION`, `DESCEND`, `ASCEND`, `MAINTAIN_ALTITUDE`, `MAINTAIN_DEPTH`, `HOVER`, `LIMIT_SPEED` | — |
| Predicted targets, offsets and relationships | `PURSUE`, `EVADE`, `ORBIT`, `INTERCEPT`, `LEAD_TARGET`, `RENDEZVOUS`, `LEASH`, `ELLIPTIC_ORBIT`, `SPRING`, `ELASTIC_FOLLOW` | `FOLLOW`, `FOLLOW_OFFSET`, `TRAIL`, `LEAD`, `ESCORT`, `GUARD`, `ANCHOR`, `RETURN_HOME`, `ORBIT_POINT`, `ORBIT_TARGET`, `SPIRAL_IN`, `SPIRAL_OUT`, `RELATIVE_ORBIT`, `MOVE_TO_OFFSET`, `MAINTAIN_RELATIVE_POSE` | — |
| Translation with facing | `STRAFE` | `CIRCLE_STRAFE`, `BACKPEDAL`, `APPROACH_FACING`, `RETREAT_FACING`, `SEEK_WHILE_AVOIDING`, `FOLLOW_WHILE_FACING`, `ORBIT_WHILE_FACING` | — |
| Orientation | `ALIGN_ORIENTATION`, `FACE_TARGET`, `FACE_VELOCITY`, `LOOK_AHEAD`, `MATCH_ORIENTATION`, `MATCH_ANGULAR_VELOCITY` | `KEEP_FACING` | — |
| Paths, regions, fields and exploration | — | `AVOID_REGION`, `WANDER`, `ROAM`, `PATROL`, `PING_PONG`, `RANDOM_POINT`, `LANE_FOLLOW`, `LANE_CENTER`, `KEEP_SIDE`, `PATH_FOLLOW`, `CORRIDOR_FOLLOW`, `FLOW_FIELD`, `VECTOR_FIELD`, `SURFACE_FLOW`, `CLIMB_DIRECTION`, `FOLLOW_SURFACE`, `TERRAIN_FOLLOW`, `RESUME_PATH` | — |
| Neighbors and coordination | — | `SEPARATE`, `COHERE`, `ALIGN`, `FLOCK`, `QUEUE`, `SLOT_FOLLOW`, `FORMATION_CENTER`, `FORMATION_SLOT`, `YIELD`, `GIVE_WAY`, `PASS_LEFT`, `PASS_RIGHT`, `OVERTAKE`, `MERGE`, `SURROUND`, `ENCIRCLE`, `YIELD_UNTIL_CLEAR` | — |
| Host maneuvers | — | — | `DOCK`, `LAND`, `TAKEOFF` |
| Tactical and timed decisions | — | — | `TAKE_COVER`, `PEEK`, `HIDE`, `BREAK_LINE_OF_SIGHT`, `GAIN_LINE_OF_SIGHT`, `MAINTAIN_LINE_OF_SIGHT`, `FLANK`, `BEHIND_TARGET`, `FRONT_TARGET`, `KITE`, `CHASE`, `DISENGAGE`, `PANIC`, `DODGE`, `SIDESTEP`, `JUKE`, `BLOCK`, `SCREEN`, `BODYGUARD`, `CUT_OFF`, `HERD`, `CORRAL`, `PUSH`, `RETREAT_TO`, `WAIT` |

An AI receiving an intent should first identify its classification, then resolve the necessary host observations/decisions, choose a documented primitive or composition and realize it with available movements. Example: `TAKE_COVER` requires host cover candidates, evaluation and perception; RGN can rank supplied candidates and navigate to one, but the label is not a native cover-discovery algorithm. `LAND` and `TAKEOFF` require declared physical capabilities/ports, not just downward/upward steering.

## 21. Source of truth and known boundaries

### Primary sources (current checkout and public guides)

| Topic | Source |
|---|---|
| Product overview | [README.md](../README.md) |
| Current implementation task | `objectif.md` |
| C++ world and movement | [docs/cpp/world/README.md](cpp/world/README.md) |
| C++ navigation and repair | [docs/cpp/navigation/README.md](cpp/navigation/README.md) |
| C++ control | [docs/cpp/control/README.md](cpp/control/README.md), [modes.md](cpp/control/modes.md), [recipes.md](cpp/control/recipes.md) |
| C++ coordination and regional streaming | [docs/cpp/coordination/README.md](cpp/coordination/README.md) |
| C++ missions | [docs/cpp/missions/README.md](cpp/missions/README.md) |
| C++ public reference and SDK example | [docs/cpp/reference/README.md](cpp/reference/README.md), [getting-started](cpp/getting-started/README.md) |
| Java world and movement | [docs/java/world/README.md](java/world/README.md) |
| Java navigation | [docs/java/navigation/README.md](java/navigation/README.md) |
| Java control | [docs/java/control/README.md](java/control/README.md), [modes.md](java/control/modes.md), [recipes.md](java/control/recipes.md) |
| Java coordination and missions | [coordination](java/coordination/README.md), [missions](java/missions/README.md) |
| Java public reference and SDK example | [docs/java/reference/README.md](java/reference/README.md), [getting-started](java/getting-started/README.md) |
| Native API and implementation | `modules/rgn-kernel/include/rgn`, `modules/rgn-kernel/src` |
| Native physical preparation | `modules/rgn-kernel/src/movement/preparation.cpp`, `modules/rgn-kernel/src/movement/cubic_motion.cpp` |
| Native execution | `modules/rgn-kernel/include/rgn/navigation/execution.h`, `modules/rgn-kernel/src/navigation/execution.cpp` |
| C ABI | `modules/rgn-c-bindings/CMakeLists.txt` |
| Java build and binding qualification | `modules/rgn-java-bindings/build.gradle.kts` |
| Tests and profiling | [tools/test/DEVELOPMENT.md](../tools/test/DEVELOPMENT.md), [tools/profiling/README.md](../tools/profiling/README.md), [docs/evidence](evidence) |
| Licensing and provenance | `modules/LICENSE`, [third_party.md](../third_party.md) |

### Archived qualification sources

The historical documentation snapshot at `c19ed2c01f8b546a606d94f6ecbe0331541d4b67` preserves dated qualification records and measurements. Consult the current SDK for API signatures.

- [Kernel and U07 qualification](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#u07-performance-qualification)
- [Navigation and regional/any-angle evidence](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/navigation.md)
- [Studio qualification](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/studio.md)
- [Build/platform/JNI qualification](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/build.md)

### Refresh procedure for an AI reading a newer revision

1. Resolve the actual installed SDK version and Git revision; do not mix `main` and an older SDK.
2. Compare the public guides, native headers, Java reference and generated C families with this map; regenerate inventory sections after API changes.
3. Read `objectif.md`, `third_party.md` and the current build/validation instructions; run the inventory check against the checked-out source.
4. Update algorithm keys, package paths, owner lifetimes and status behavior from the actual source.
5. Verify the smallest executable example for the chosen domain, then add physical host validation, execution, regional and multi-agent features incrementally.
6. Attribute measured performance to its exact environment and workload; rerun when deploying to a different host or substantially changing inputs.

### Boundaries of this map

- Repository-wide subsystem and documented public API coverage is intentional. The document is not a full symbol-by-symbol AST, generated ABI dump or enumeration of all repository files, including test and fixture material.
- The tree and key source implementations were inspected; not every line of every file was independently audited. No native build, test suite, or benchmark was executed as part of this document creation.
- The AI adapter tools and external JSON in section 16 are proposed integration architecture, not existing RGN APIs.
- RGN's generic movement model does not itself establish a certified host physics engine, animation system, perception system or arbitrary agent capability.
- Automated tactical analysis, full cross-platform qualification, production deployment fitness and comparative performance against other engines require separate evidence. Consult the current platform test results and release artifacts.
- This map is versioned with the project. Its generated inventories are checked against the source, while the architectural explanations and qualification claims require review when their underlying contracts change.

**Final instruction for consuming AI agents:** when in doubt, trust the exact versioned source and current physical observation over an inferred API, a predicted trajectory or this derived document. RGN's design is built around bounded proposals and verified, observed execution; preserve that design in every integration.
