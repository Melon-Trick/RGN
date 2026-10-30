# RGN

[Source repository](https://github.com/Melon-Trick/RGN) · [Product identity and migration](docs/product_identity.md)

RGN is an engine-agnostic navigation stack. The repository contains
its C++20 implementation as the `native` package, a Java 25+ SDK under
`modules/rgn-java`, and engine/game adapters under `platforms`. The Java package
targets the stable C ABI without binding to compiler-specific C++ symbols. A
future JavaScript binding can use the same contract independently.

Volumetric navigation, ground navigation, arbitrary surfaces, multi-domain
routing, tactical queries, local avoidance and directional movement compile
into one library. The native package has no Unreal Engine dependency,
submodule, nested Git repository or build-time download. The optional
laboratory is isolated under `test` and retains JSON/NDJSON validation evidence.

Runtime defaults and operational budgets have one cross-language source of truth in
[`config/navigation.schema.json`](config/navigation.schema.json). The ownership rules and current
migration rules are documented in
[`docs/configuration_architecture.md`](docs/configuration_architecture.md). The complete navigation
strategy, verified capability inventory and debt-exit criteria live in [`strat.md`](strat.md).

Current issue status lives in [tickets.md](tickets.md). Follow [convention.md](convention.md)
for ticket types, lifecycle, evidence and issue-prefixed commit titles.
Start with the [developer handoff](docs/HANDOFF.md) for the current baseline,
open failures, setup, focused validation and reproducible Studio scenes.
Find shared services, framework contracts and owned helpers in the
[framework map](docs/frameworks.md), and C transport packages in the
[FFI guide](modules/rgn-engine/src/ffi/readme.md).
For the C++/Java contribution path and a searchable, composable validation
catalog, start with [SDK development](docs/sdk_development.md).

The C++ and Java Engine APIs accept fluent configuration callbacks for agents, world geometry
and physical link envelopes, with no terminal builder call. See
[configuration examples and physics integration](docs/navigation_engine.md#configure-in-one-call).

[Traffic-aware route reconsideration](docs/traffic_routing.md) is opt-in per agent,
with physical forecasts, gain thresholds, cooldown and matching C++/C/Java/Studio controls.

The SDK also exposes [incremental routes and flow fields](docs/incremental_routes.md),
sharing retained LPA*/D* Lite state across destination queries and graph revisions,
with fine-domain adapters and fluent strategy selection in C++ and Java.
The [bounded CBS service](docs/multi_agent_planning.md) jointly plans coarse
multi-agent schedules with continuous sphere separation, waits and portal identities.
[Formation assignment](docs/formations.md) adds bounded minimum-cost target placement,
with six layouts, passage compression and caller-supplied route costs.
[Physical CBS admission](docs/physical_cbs.md) coordinates departures of prepared
trajectories and finite route catalogs in Engine and Studio, with cancellation,
deadlines and memory limits. [Moving formations](docs/moving_formations.md)
share continuous, terrain-checked trajectories and an atomic group executor.
The optional [Vulkan backend](docs/gpu_routing.md) computes shared destination
fields using the same graph and cost contract as the CPU implementation.
CPU remains the default; the retained hardware measurements do not show a GPU
speedup on the tested workloads.

## Shared navigation contracts

C++, the stable C ABI and Java share query policies, retained results, ownership,
extension callbacks and configuration builders. ABI 1.122 exposes 551 functions;
the parity guard checks 51 configuration families and editor policy codecs.

Volume and Surface share an optional [terrain residency policy](docs/terrain_residency.md)
with motion prediction, corridor pins and eviction weighted by rebuild cost.
Native [path batches](docs/path_batches.md) retain complete queries and return ordered results.
[Congestion and temporal reservations](docs/navigation_coordination.md) add retained cost policies
and atomic departure scheduling. Engine agents can gate their ordinary motion against a
published reservation, configured through the C++/Java chains.
Native [arrival placement](docs/arrival_placement.md) prepares contained group destinations
with geometry-ordered grids or minimum-cost perimeters. C++, C and Java share the
same admitted service; Studio queries and certifies the resulting routes separately.
[Physical model forecasts and execution](docs/driven_motion.md) share the native
controller, atomic group recovery and Studio runner. [External action proposals](docs/action_trajectories.md)
can execute under Engine reservations; Studio also recovers composite action groups.
Full-state action callbacks preserve model state across transitions, interruption
and recovery. [Observed physical avoidance](docs/physical_avoidance.md) constrains
applied motion using individual speed, acceleration and jerk limits. Development
checkpoints, remaining regressions and validation scope remain tracked under PLAN-001.
See the [contract inventory and validation limits](docs/extensibility_audit.md).

Providers, planners, motion models, smoothing, avoidance, inspection and corridors
use shared contracts with explicit domain capabilities. Streaming, archives,
spatial queries, raycasts, reachability, tactical ranking, tracking, autonomous
navigation and [standalone post-processing](docs/path_post_processing.md) also
have retained C/Java APIs. The inventory links each contract and its tests.

The editor/headless runner share [persistence and effective-query reports](docs/consumer_contracts.md).
Unsupported modes and nonserializable callbacks are refused explicitly. Contract
parity does not certify every platform, timing bound or physical interaction;
outstanding guarantees remain in [tickets.md](tickets.md).

## Navigation Studio — visual regression workbench

Launch from the repository root with `.\modules\rgn-studio\run.ps1` (PowerShell) or
`./modules/rgn-studio/run.sh` (Linux/WSL/macOS). These scripts build and launch the existing editor.

[Navigation Studio](modules/rgn-studio/README.md) is the desktop workbench for reproducing
navigation problems: edit or import the source terrain, configure individual agents,
inspect native meshes/corridors, execute routes and seek through recorded states.
It is a development and validation entry point, not just a demo renderer. A useful
bug report includes its exported JSON, which embeds the scene, agent policies,
measured run metrics and the first failure location.

The editor checks capsule/box sweeps against source geometry and other agents with
the internally retained Jolt library. Reports distinguish arrival, collision failures
and missing physical validation. Each agent has separate jump, drop, climb and ladder
permissions and limits. Native action sessions execute checked ballistic arcs and
authored climbing/ladder rails. Agents can also execute retained native vehicle,
six-DoF or host motion models, with shared GUI/headless state, controls and reports;
see [editor dynamics](docs/editor_dynamics.md). Full contact response remains
separate; a successful route does not certify physics.
The existing native/corpus/performance suites and the physical laboratory remain
required. See the [tool replacement audit](modules/rgn-studio/TOOL_AUDIT.md).

Run the editable 24-map catalog **without opening a window** with
`python modules/rgn-studio/headless.py --all`. The headless executable and GUI share
the same fixed-step runner; their report comparison is a separate desktop test.
Use the `editor-headless` CMake preset to build without graphics dependencies.
The current catalog passes all 24 scenarios and 24 additional route/terrain variants
on Windows and Linux ARM64. Configurable duration, speed and slowdown checks turn
an arrival outside the quality policy into a campaign failure. See the
[retained evidence](test/benchmarks/reports/map-fluidity-20260915/README.md) and
[commands and limits](modules/rgn-studio/README.md#tester-toutes-les-cartes-sans-fenêtre).

Single-Volume route repair, bounded rejoin and complete diagnostics are shared by C++/C/Java.
See [route repair](docs/route_repair.md). Priority-based semantic areas also expose
[shared native policies and annotations](docs/semantic_areas.md).

## Native package

The native module graph, ownership rules and long-term change protocol are documented in
[docs/native_architecture.md](docs/native_architecture.md).

```text
native/
├── include/rgn/  installed public API
├── src/                       C++ implementations
├── internal/                  private headers
├── licenses/                  third-party licence texts
├── tests/                     fixtures, integration tests and consumer test
└── cmake/                     source manifest and package configuration
```

Headers and implementations are separated. Test fixtures and private module
headers are never installed. Internally, Foundation, World, Planning,
Registries, Providers, Observability, Runtime, Engine, the C API and optional backends
compile as independent object targets. Native C++ consumers use:

```cpp
#include <rgn/rgn.h>
```

This primary header contains only the stable construction and direct-query
core. Applications that intentionally use the complete runtime can include
`<rgn/navigation/navigation.h>`. C and foreign-language bindings
include `<rgn/native_api.h>` directly; the C ABI is not pulled into
C++ translation units implicitly.

```cmake
target_link_libraries(your_target PRIVATE RGN::Native)
```

C and foreign-language adapters use the deliberately small shared boundary:

```cmake
target_link_libraries(your_target PRIVATE RGN::CAPI)
```

Its ABI, ownership and threading contracts are documented in
[`docs/api_stability.md`](docs/api_stability.md). `RGN::PluginSDK`
is a separate stable C contract for runtime plugins.

The public namespace remains `rgn`.

## Java SDK

The JPMS module and public package are both `fr.vriege.rgn`. The SDK
uses Java FFM, checks its required C ABI through the versioned native function table,
and covers the high-level engine, Ground/Surface/Volume regions, paths, snapshots,
asynchronous scheduling, trajectories and movement controllers. Run its complete contract, ABI-layout and real native
integration suite from PowerShell:

```powershell
.\modules\rgn-java\run_tests.ps1
```

See [`modules/rgn-java/README.md`](modules/rgn-java/README.md) for loading,
deployment, Javadoc and lifecycle guidance. The Java SDK remains actively maintained,
with its own architecture, ABI, native integration and publication checks.

## Capabilities

- Sparse volumetric occupancy with chunking and dynamic updates.
- Immutable navigation snapshots for isolated, revision-stable queries.
- Priority-based asynchronous queries with cancellation, deadlines and queue budgets.
- Incremental hierarchy repair limited to the ancestors of changed voxels.
- Memory-budgeted chunk streaming driven by hysteresis-based navigation invokers.
- Versioned, checksummed world archives with ordered local occupancy deltas.
- A global chunk-connectivity graph reused by immutable snapshots and long routes.
- Runtime modifier volumes for forbidden areas, usage flags and weighted costs.
- `MoveTo`, waypoint and tracked-target navigation with automatic revision replans.
- Executable transition actions with handler capacity, reservation and timeout.
- Bounded query traces, structured logs and renderer-independent debug frames.
- A*, Theta*, Lazy Theta* and Dijkstra, selected through the C++ and Java query APIs.
- Orientation-state kinematic A* with turning-radius and reverse constraints.
- Hard agent-radius validation and clearance-weighted safe routing.
- Incrementally propagated clearance gradients for wall-aware movement.
- Constraint-preserving shortcuts and volumetric corridors, with composable
  Hermite, Catmull–Rom and natural-spline curves, coordinate/gradient optimizers,
  shared curvature/clearance settings and C++/C/Java configuration.
  See [algorithms and guarantees](docs/smoothing_algorithms.md).
- Collision-validated continuous trajectories with arc-length sampling,
  curvature-aware speed and local retargeting without another graph search.
- Sphere, capsule and oriented-box collision shapes for agents and externally
  controlled moving obstacles.
- Versioned moving reference frames for platforms, including velocity-based
  prediction and deterministic stale-path detection.
- Pluggable ground-vehicle and 6-DoF motion models with traction, braking,
  gearing, aerodynamic forces, stall and rollover diagnostics.
- Ballistic and guided traversal links retaining executable speed, gravity,
  duration and entry/exit constraints.
- Budgeted spatial projection, deterministic random/reachable-point queries
  and automatic deduplicated transitions between nearby providers.
- Per-region voxel resolution and a streamed, locally rebuildable surface
  runtime driven by navigation invokers.
- Separate geometric length, weighted cost and minimum-clearance diagnostics.
- Multi-volume and multi-domain routing with managed same-domain connections plus explicit,
  locomotion- and action-gated gameplay transitions.
- Navigation on floors, walls and ceilings with arbitrary gravity directions.
- Ground-navmesh construction and path queries.
- Acceleration-, deceleration- and jerk-bounded path following, ORCA and context steering with priority,
  repulsion, cohesion, wall constraints and deterministic stuck recovery.
  Both native solvers are available through owned Java bindings and typed configuration
  callbacks, with eight shared steering intents and per-agent ORCA velocity planes.
- Seed-based reachability pruning and coarse-to-full staged navigation builds.
- A versioned C ABI (`native_api.h`) with sized structures, capability discovery
  and compatibility entry points for future Java, JavaScript and other bindings.
- A versioned native plugin ABI with transactional loading, safe deferred
  unloading and extension points for geometry, planning policies, providers
  transition actions and hot-path physical motion models.
- Semantic costs, raycasts, cone casts, tactical regions and visibility.

## Build

```sh
cmake --preset native-dev
cmake --build --preset native-dev
ctest --preset native-dev
```

Optional domains remain compiled into the same native target:

```sh
cmake -S . -B build \
  -DRGN_NATIVE_ENABLE_AVOIDANCE=ON \
  -DRGN_NATIVE_ENABLE_GROUND=ON
```

The `native-minimal` preset validates the volumetric core without ground or
avoidance. Configuration also rejects forbidden upward dependencies, such as a
Planning source including Runtime or a World source including Providers.

The clearance-field benchmark has a dedicated optimized preset. It reports
cold, warm and locally invalidated query costs as well as cache statistics:

```sh
cmake --preset native-benchmark
cmake --build --preset native-benchmark
./build/native-benchmark/native/benchmarks/rgn.clearance-benchmark
./build/native-benchmark/native/benchmarks/rgn.registry-pipeline-benchmark
./build/native-benchmark/native/benchmarks/rgn.navigation-pipeline-benchmark
./build/native-performance/native/benchmarks/rgn.runtime-scalability-benchmark
./build/native-performance/native/benchmarks/rgn.production-runtime-benchmark
./build/native-performance/native/benchmarks/rgn.multi-domain-benchmark
./build/native-performance/native/benchmarks/rgn.navigation-engine-benchmark
./build/native-performance/native/benchmarks/rgn.trajectory-benchmark
./build/native-performance/native/benchmarks/rgn.advanced-runtime-benchmark
./build/native-performance/native/benchmarks/rgn.ground-scenarios-benchmark
```

The production-runtime benchmark measures checksummed archive round-trips,
global routing over 256 chunks and 100,000 indexed lookups through 4,096
immutable modifier volumes. It emits raw timings and checksums so regressions
can be compared without hiding work behind a synthetic score.
The navigation-engine benchmark separately measures the current public facade:
provider registration, generated inter-region transitions, agent ownership,
route creation and movement updates. Lower-level benchmarks intentionally keep
calling their subsystem APIs so kernel regressions remain attributable.
On the reference WSL Release run from 2026-08-28, the 4,096-volume modifier
snapshot took 1.13 ms and its 100,000 indexed lookups took 6.05 ms. After the
typed-topology extraction, the median 2026-08-29 WSL Release run rebuilt the
256-node chunk graph in 0.158 ms and resolved 1,000 full-span routes in
13.93 ms.

The full-stack Release benchmark uses the `native-performance` preset. On the
reference WSL run from 2026-08-28, an immutable snapshot was captured in
0.0035 ms, 24/24 asynchronous obstacle-course queries completed in 5.62 s with
four workers, and context steering advanced 200 agents for 10 steps in
78.16 ms. These are reproducible baselines, not universal hardware claims.
After the steering-pipeline extraction, the 2026-08-29 WSL Release run advanced
the same 200 agents in 91.87 ms with deterministic checksum `407.158`, within
the observed host-load variance of the original monolithic implementation.

The navigation-pipeline benchmark generates a three-wall 3D zigzag, a
narrow-versus-wide passage and short/long dynamic-replan cases. A representative
WSL Release run reduced the zigzag from 89 to 21 points and from 88.00 to 74.08
world units. The large-agent route increased minimum clearance from 0.50 to
1.50. With continuous collision validation enabled, the long obstructed
corridor's suffix repair expanded 556 nodes in 18.96 ms while a complete replan
expanded 15,784 nodes in 26.53 ms.

On that generated zigzag, the complete processed query costs 27.16 ms versus
23.83 ms raw (about 14% overhead) for policy checks, continuous clearance,
corridor construction and trajectory metadata.

The short dynamic case also favors suffix repair at 165 expanded nodes versus
513 for a complete replan. Suffix validity is computed once backwards and
reused by every rejoin candidate instead of repeatedly scanning the same path.
The standalone [LPA*/D* Lite service](docs/incremental_routes.md) retains coarse graph
search state, including moving sources. Its fine-domain and Engine/Studio adapters remain open.

The reproducible umbrella runner executes every native benchmark plus 20
seeded reciprocal-avoidance scenarios, including true vertical flight,
six-direction crossings, 384-drone swarms, mixed shapes, extreme radii,
prediction horizons and wall pressure:

```sh
./test/benchmarks/run_saved_benchmarks.sh
```

CMake owns the benchmark inventory and emits the executable manifest consumed
by both saved-suite runners. Every executable is also a correctness contract;
the optimized `benchmark-contracts` CI job runs all of them on every push, and
the weekly soak repeats the same Release verification. Timing values below and
under `test/benchmarks/baselines` are dated observations rather than evergreen
performance claims. Baseline entries using plain `key=value` are telemetry-only;
`key==value`, `key<=value` and `key>=value` are executable contracts. This keeps
machine-dependent timing samples separate from deterministic correctness and
reviewed performance budgets.

Catalogs, correctness thresholds, reference-machine metadata and reviewed
outputs are versioned under `test/benchmarks`. Generated runs remain separate
so a local measurement never silently rewrites a baseline.

For CLion, select the `ide-dev` CMake preset and reload the CMake project. It
loads the complete workspace (native modules, tests, benchmarks, tools and the
3D laboratory) with compile commands and debug symbols enabled. It uses
`RelWithDebInfo` so the large volumetric and physics scenarios remain practical
inside the IDE; a target-specific unoptimized Debug profile can still be used
when stepping through third-party physics internals. `native-dev` remains the
lighter profile for work restricted to the native package. The complete preset
also keeps Windows and WSL build trees separate to prevent cross-toolchain CMake
cache corruption.

Every native implementation module remains a real, indexable CMake target even
when that capability is excluded from the selected product. CMake also rejects
any `.cpp` that has not been assigned to exactly one native module, so new files
cannot silently become orphaned in CLion.

Strict first-party static analysis is part of the build. It combines Clang's
semantic analyzer with curated bug-prone, concurrency, performance,
portability, Core Guidelines, modernization and readability checks. Every
diagnostic is an error. Integrated upstream sources are deliberately excluded;
their first-party adapters remain covered.

First-party C and C++ formatting is enforced with the repository's versioned
`clang-format` policy. The PowerShell runner automatically uses LLVM bundled
with CLion when `clang-format` is not in `PATH`:

```powershell
.\tools\format\run_clang_format.ps1
.\tools\format\run_clang_format.ps1 -Check
```

The same operations are available as the CMake targets `format` and
`format-check` and are checked in CI.

From PowerShell (including a stock CLion installation):

```powershell
.\tools\lint\run_clang_tidy.ps1
```

From Linux or WSL with `clang-tidy` installed:

```sh
./tools/lint/run_clang_tidy.sh
```

JetBrains-specific inspections can also be exported headlessly after closing
CLion (the IDE does not permit a second inspection instance):

```powershell
.\tools\lint\run_clion_inspections.ps1
```

Reports are written below `build/Windows/clion-inspections` and can be imported
through CLion's **Code | Analyze Code | View Offline Inspection Results**.

Java quality uses two complementary analyzers for `modules/rgn-java`. Qodana Community JVM runs the versioned IntelliJ
recommended inspection profile, while SonarQube for IDE performs local,
standalone maintainability analysis. The repository Gradle root composes the
three products described in [the build guide](docs/gradle_build.md); the Java
module retains the shared IntelliJ profile and Sonar IDE dependency. Sonar is
not connected to a server and requires no account, URL or token. No Docker
runtime is required. Close IntelliJ before invoking its headless inspector;
inspections remain live inside the IDE while it is open:

```powershell
.\tools\lint\run_java_inspections.ps1
```

Local IntelliJ reports remain under `build/Windows/intellij-inspections`.
Qodana also runs natively in CI. SonarQube for IDE remains deliberately local;
the CI workflow contains no Sonar server, credentials or upload step.

Java formatting is enforced with Palantir Java Format through Spotless. The
pinned formatter covers the Java SDK, normalizes
source layout and imports, and rejects wildcard imports. Javadoc reflow is
deliberately disabled to preserve the SDK's structured `{@snippet}` examples:

```powershell
.\tools\format\run_java_format.ps1
.\tools\format\run_java_format.ps1 -Check
```

For incremental development feedback, use an existing configured build:

```sh
python tools/test/development.py --scope actions
python tools/test/development.py --scope bindings
```

This builds only the selected targets, checks the exact CTest selection and runs
the complete Java FFM suite through Gradle without compiling Java twice.
Use `--scope full` for the configured full suite; controlled performance campaigns
remain separate. [Scopes, automatic selection and measured reports](tools/test/DEVELOPMENT.md).

The complete native Windows suite can also be built and tested directly from
PowerShell. The runner discovers CLion, exposes its MinGW runtime DLLs and
isolates each CTest child when required, preventing blocked Windows loader
dialogs:

```powershell
.\tools\test\run_native_tests.ps1
```

Reproducible CPU flamegraphs for all native benchmarks are generated through
WSL. Raw samples, textual hotspots, metadata and interactive SVGs remain in the
ignored `build/profiling/runs` tree:

```powershell
.\tools\profiling\run_flamegraphs.ps1
```

See `tools/profiling/README.md` for single-benchmark runs and artifact details.

## Closed-loop validation laboratory

The optional `test` package connects the production native target to a seeded
physical world, live 3D inspection and durable telemetry without adding any
dependency to the installed library:

```sh
cmake --preset lab
cmake --build --preset lab
ctest --preset lab
```

Jolt simulates the terrain, dynamic capsule and moving obstacle independently
from the navigation volume. The runner checks deterministic replay, an A*
oracle, continuous physical execution, replanning, collision absence, numeric
stability and query budgets. JSON/NDJSON retains geometry, routes, physical states
and failures. Navigation Studio provides the visual workbench. Details are documented in
`test/lab/README.md`.

## Source-tree integration

```cmake
add_subdirectory(path/to/RGN)
target_link_libraries(your_target PRIVATE RGN::Native)
```

Plugins compile against the header-only SDK and do not link the runtime:

```cmake
add_library(your_plugin MODULE plugin.c)
target_link_libraries(your_plugin PRIVATE RGN::PluginSDK)
```

The complete ABI and lifetime contract is documented in
[`docs/plugin_sdk.md`](docs/plugin_sdk.md).
Query configuration, provider revisions and explicit unsupported-policy results are described in
[`docs/plugin_query_contract.md`](docs/plugin_query_contract.md).

## Installed-package integration

```sh
cmake --install build --prefix /your/prefix
```

```cmake
find_package(RGN CONFIG REQUIRED)
target_link_libraries(your_target PRIVATE RGN::Native)
```

## Clearance-aware pathfinding

```cpp
using namespace rgn;

QueryOptions options;
options.traversal.agentRadius = 0.5F;
options.traversal.preferredClearance = 2.0F;
options.traversal.clearanceWeight = 8.0F;

const PathResult result = NavigationPlanner::findPath(
    volume, start, goal, options);
if (result) {
    const float length = result.path.length;
    const float weightedCost = result.path.cost;
    const float minimumClearance = result.path.minimumClearance;
    const auto& safeTube = result.path.corridor;
    for (const PathPoint& point : result.path.points) {
        const Vec3 direction = point.direction;
        const float curvature = point.curvature;
        const float speed = point.recommendedSpeed;
        const float clearance = point.clearance;
    }
}
```

`QueryOptions` groups settings by responsibility: `search`, `traversal`,
`postProcessing`, `trajectory`, `hierarchy`, `kinematic`, `execution`, and
`policies`. Each value object validates its own invariants through `valid()`.

Path post-processing is exposed through the single
`NavigationPathPostProcessor` facade in the `pathfinding/post_processing`
package. Segment validation, shortcut and smoothing optimization, corridor
construction, and trajectory annotation remain private compile-time stages;
the stage sequencing itself adds no virtual dispatch.

Shortcutting and smoothing use the same agent radius, query filter, semantic
cost calculator and clearance penalty as the search. Candidate curves are
validated at no more than half-voxel spacing and through voxel ray traversal.
If a candidate changes policy cost beyond `postProcessCostTolerance`, it is
rejected locally; a final validation can still restore the raw path. Corridor
samples describe a conservative free-space tube through `availableRadius`.

`Volume::clearance()` is backed by a sparse, horizon-limited field. Samples are
created lazily in 4×4×4 tiles and accelerated by a bounded Euclidean propagation
layer when the configured voxel budget permits it. Static and dynamic occupancy
updates propagate locally; larger volumes retain the sparse exact fallback.
`clearanceGradient()` returns the direction of increasing free space for
wall-aware steering. `clearanceFieldStats()` exposes hit, miss, propagation,
sample and invalidation counters for profiling;
`clearClearanceFieldCache()` provides an explicit cold-start control for tools
and benchmarks.

The complete implementation lives in the internal `VolumeClearanceField`
component: exact fallback, lazy tile cache, bounded propagation, gradients,
invalidation and telemetry share one focused ownership boundary. It consumes a
lightweight `VolumeOccupancyView`, also used by `VolumeHierarchy`, so neither
hot component calls back through the public `Volume` facade or a virtual
interface. Grid bounds and center calculations are centralized in one geometry
primitive to keep both components in the same coordinate convention.

Local traversal is isolated in the internal `VolumeTraversalQuery` component.
Neighbour expansion and closest-free searches share one locked occupancy view
instead of reacquiring the public `Volume` lock for every visited voxel.
`VolumeReachability` reuses the same traversability contract and returns a
pruning analysis; `Volume` remains responsible only for applying that analysis
through its occupancy transaction. World-to-voxel conversion and cardinal
directions are shared geometry primitives rather than repeated formulas.

On the 2026-08-28 Release reference run, 21,952 clearance samples averaged
183.45 ns cold, 76.31 ns warm and 81.08 ns after a local dynamic update. The
incremental pass retained 20,224 cache hits while recomputing 1,728 invalidated
samples.

On the local-query reference case, the single-view closest-free component took
12.30 µs versus 14.40 µs for the characterized per-voxel-lock baseline, a 1.17×
speedup. Reachability analyzed and pruned a 32³ split volume in 19.05 ms.

## Registry-compiled queries

Registries are part of the control plane, not the pathfinding hot path.
Planner, provider, cost, constraint and heuristic registries use distinct
generational handle types. A stale handle cannot resolve to a replacement
entry, and handles from different registries cannot be mixed accidentally.

`NavigationQueryCompiler` resolves registry entries once and produces an
independent `CompiledQueryPipeline`. Executing that pipeline performs no
registry lookup and acquires no registry lock:

```cpp
NavigationPlannerRegistry planners;
NavigationCostRegistry costs;
NavigationConstraintRegistry constraints;
NavigationHeuristicRegistry heuristics;

const auto planner = planners.registerPlanner(
    makeVolumePlannerDescriptor(SearchAlgorithm::aStar));

if (planner) {
    NavigationPipelineRequest request;
    request.planner = *planner;
    request.options.agentRadius = 0.5F;

    NavigationQueryCompiler compiler{
        planners, costs, constraints, heuristics};
    const auto compiled = compiler.compile(request);
    if (compiled) {
        const PathResult path = compiled.pipeline->execute(volume, start, goal);
    }
}
```

Compiled pipelines retain resolved policies and an optional planner lifetime
token. They remain usable after the corresponding registry entries are
removed. On the reference WSL Release run from 2026-08-28, compiling a fully
resolved pipeline took roughly 56–65 ns over 100,000 iterations. Direct and
compiled path execution produced identical checksums and remained within the
normal run-to-run timing variance of the underlying search.

## Runtime snapshots and asynchronous queries

```cpp
VolumeRegistry registry;
registry.registerVolume(volume);
const auto snapshot = registry.captureSnapshot();

NavigationQueryScheduler scheduler({4, 1024});
AsyncNavigationQuery query;
query.snapshot = snapshot;
query.start = start;
query.goal = goal;
query.priority = 10;
query.maximumRuntime = std::chrono::milliseconds(8);

NavigationQueryHandle handle = scheduler.submit(std::move(query));
// handle.cancel() is safe while queued or running.
```

Each query sees exactly the captured volume revisions. Cancellation and
deadlines are checked in hierarchical and detailed searches. Queue capacity,
maximum queue wait, worker count and node expansion limits are explicit
budgets. `NavigationQueryScheduler::stats()` reports queue high-water mark,
queue latency and execution time.

The public scheduler remains a small facade. Its concurrent control block,
stable priority queue, lifecycle metrics and query executor are separate
private components under `internal/runtime/query_scheduler`; none of those
implementation headers are installed with the package. This keeps worker
orchestration independent from result synchronization, queue policy and path
execution while preserving one native library for consumers.

Snapshot volumes expose `shared_ptr<const Volume>` all the way through path
coordination and multi-volume raycasts. Occupancy, dynamic-source counters,
hierarchy, clearance propagation, revision and hierarchy telemetry belong to
one internal `Volume::State` generation. A capture shares exactly that object;
the live volume clones it once before its next mutation. Static and dynamic
obstacles and every derived structure therefore remain coherent in older
generations without a full copy during capture.

The dedicated Release benchmark captures 20,000 snapshots of a volume holding
8,192 occupied voxels. Across eight reference WSL runs from 2026-08-28, direct
capture has a 197 ns median. Static occupancy and dynamic-source counters use
shared 8×8×8 pages; propagated distance arrays and SVO hierarchy maps are paged
too.
Only affected pages detach. The median first write after sharing is 0.98 ms for
static occupancy and 0.62 ms for a dynamic source on the same case, down from
the earlier 7.3–8.7 ms whole-volume baseline.

The later `VolumeMutation` extraction was checked against its parent commit in
five alternating Release pairs on the same WSL session. Median capture was
290 ns versus 304 ns, the first static write 1.419 ms versus 1.478 ms, and the
first dynamic write 0.703 ms versus 0.752 ms. The absolute timings varied with
host load, but the paired comparison found no extraction regression.

All static and dynamic edits commit through the internal `VolumeMutation`
component. `Volume` validates requests and owns the lock; the mutation component
then detaches the generation when necessary and updates source counts, cache
invalidation, distance propagation, hierarchy and revision as one operation.
Count-only source changes skip derived updates, while no-op batches do not
detach state or advance the generation. Query-cache samples and their counters
remain internally synchronized performance data; they do not change the
navigation semantics of a generation.

The paged spatial hierarchy is owned by the internal `VolumeHierarchy`
component. It encapsulates leaf masks, parent layers, full-child masks, full
rebuilds and incremental propagation. `Volume` only supplies the committed
occupancy view and retains transaction/revision orchestration, so hierarchy
storage can evolve without turning the public volume type into a god object.

`NavigationNavigator` builds on the same scheduler for `moveTo`, multi-waypoint
and tracked-target requests. It automatically replans when a captured volume or
an intersecting `NavigationModifierSystem` region changes. Domain transitions
are executed through `NavigationActionSystem`, whose handlers reserve bounded
capacity for doors, jumps, elevators, gravity changes or application-defined
actions.

The navigator's public type is a stable owning facade rather than a container
for runtime internals. A private query pipeline captures immutable world and
modifier generations, composes filters and submits budgeted work; a separate
non-virtual state machine owns request lifecycle, path consumption, movement,
tracking and replanning. The installed package exposes neither component.

Arbitrary-surface navigation follows the same separation. The public
`SurfaceNavigationProvider` only publishes immutable graph generations and
coordinates thread-safe updates; private geometry, graph-building and search
components own vertex welding, adjacency construction, projection and A*.
Queries share their graph generation without copying every patch and honor the
standard cancellation and deadline controls.

The dedicated Release benchmark builds an 8,192-patch surface and repeats 50
corner-to-corner queries. On the reference WSL run from 2026-08-29, the build
took 19.1 ms and queries averaged 240 microseconds while sharing the immutable
graph generation.

Context steering is likewise a staged private pipeline: spatial-neighbourhood
construction feeds a velocity solver, then a recovery integrator updates agent
state. Pair-specific policies remain a constant-time lookup in the hot scoring
loop; the public system owns only agent registration and step orchestration.

## Generic navigation domains and movement actions

RGN does not impose a closed list of movement modes. `NavDomain` and
`NavAction` are distinct, strongly typed 64-bit identifiers derived from stable,
application-owned names. The provided `ground`, `volume` and `surface` domains
are convenience presets for the bundled providers, not an exhaustive enum.

An application can therefore add zero gravity, rail movement, a portal, a
grapple or any other mechanism without reserving a framework bit or modifying
the native library:

```cpp
constexpr NavDomain zeroGravity =
    NavDomain::fromName("com.example.navigation.zero-gravity");
constexpr NavAction teleport =
    NavAction::fromName("com.example.navigation.teleport");

NavigationAgentProfile agent;
agent.domains = {navigation_domains::ground, zeroGravity};
agent.actions = {teleport};

NavDomainTransition link;
link.action = teleport;
link.entry = entry;
link.exit = exit;
link.traversalCost = 2.0F;

actionSystem.registerHandler(teleport, {makeTeleportHandler, 8});
```

The custom provider returns `zeroGravity` from `domain()`. A link may connect
different providers or two disconnected locations in one provider. The planner
only decides whether the annotated link belongs in the route; the registered handler
owns execution, capacity, timeout, cancellation and the actual motion. A link
with no action remains a normal connection. High-level identifier sets are
intersected once before planning and do not add string work or virtual dispatch
to voxel search loops. Use globally qualified, durable names when data is
persisted or exchanged between processes.

The multi-domain planner publishes immutable graph generations. Registering touching providers in
the same locomotion domain creates a framework-owned, action-free connection automatically. The
planner never infers a domain change from geometric proximity: ground-to-volume, gravity changes,
ladders, teleports and other gameplay transitions remain explicit and action-gated. Automatic
connections are reconciled when providers arrive, disappear or are rebuilt; disabling the policy
removes only framework-owned links and preserves application-authored transitions. The latest
`NavigationTransitionGenerationReport` exposes generated, duplicate, domain-rejected, validation-
rejected and budget-limited candidates.

Queries load one generation, use an indexed list of outgoing transitions for each provider,
run a budgeted and cancellable high-level search, then pass the selected route
to a separate path assembler. On the reference WSL Release run from 2026-08-29,
the benchmark built 256 providers and 255 transitions in 6.89 ms, then resolved
50 full-chain routes in 6.37 ms total (127 microseconds per route) with checksum
`76650`.

`NavigationEngine` is the default product-level integration. It owns provider topology, regions,
agents, capability filtering, path following, semantic-action sequencing and bounded diagnostics.
Safe presets build ground navigation with bounded step, jump and fall links, while advanced build
settings and custom providers remain explicit escape hatches. A host can use the common workflow
without handling provider IDs or translating between registries:

```cpp
NavigationEngine navigation;
const NavigationRegionResult ground = navigation.buildGround(geometry, worldBounds);
const auto agent = navigation.createAgent();

navigation.navigate(*agent, movementState.position, destination);
NavigationEngineFrame output = navigation.update(*agent, movementState, deltaTime);
if (output.movement.valid)
    movementAdapter.apply(output.movement);
```

Routes are executed one provider segment at a time. At a typed cross-domain transition the service
stops ordinary path following, runs the registered `INavigationActionHandler`, then installs the
next provider segment only after the action succeeds. Removing framework-generated connections does
not remove application-authored links, and stale agent handles are rejected by generation.

The facade layout and its dependency contract are documented in
[`docs/navigation_engine.md`](docs/navigation_engine.md). `NavigationService`,
`MultiDomainPlanner`, `AgentRoutePlanner`, `MovementController` and `NavigationActionSystem` remain
available as specialized APIs for integrations that deliberately need custom ownership. They are not the
recommended application composition root.

`NavigationWorldArchive` persists streamed chunks and ordered local occupancy
deltas behind a version, byte-order marker, explicit read limits and CRC32.
Generated data uses one higher-level path: `NavigationChunkBuilder` converts a
partition result into a chunk, and `NavigationWorldArchive::addGeneratedChunks`
initializes an empty archive from the complete batch. It extracts traversable
boundary voxels, selects
neighbours globally across every adjacent chunk and every partition, and commits
only prepared copies. A failure therefore leaves both the archive and all source
chunks unchanged. Raw `addChunk` remains available only for topology that was
already authored or decoded and must be preserved exactly.

```cpp
auto chunk = NavigationChunkBuilder::fromPartitions(partitions);
NavigationWorldArchive archive;
NavigationChunkBuildSettings buildSettings;
buildSettings.workerCount = 0; // Automatic hardware-aware parallelism.
const auto topology = archive.addGeneratedChunks(
    {{1, bytes, chunk}}, buildSettings);
if (!topology) {
    // Invalid settings, duplicate IDs or a boundary budget violation.
}

// Later, replace one generated chunk without rebaking the complete world.
const auto update = archive.rebuildGeneratedChunks(
    {{changedId, changedBytes, changedChunk}}, buildSettings);
```

Incremental preparation computes the union of every replacement's old and new
geometric neighbourhood. It evaluates one additional context ring so every
rebuilt voxel sees all candidates before top-N selection, then publishes only
the affected records after the complete operation succeeds. Unaffected records
retain the same `shared_ptr`, while `chunksEvaluated`, `chunksRebuilt` and
`chunksReused` make both computation and publication scope observable. Moving a
chunk is therefore handled by the same API as changing its contents; both the
abandoned and newly occupied neighbourhoods are updated.

`NavigationConnectivityGraph` is the common coarse-routing primitive in the
`Topology` module. It publishes generic nodes and directed `NavigationPortal`
edges with explicit exit/entry positions, additional cost and application data.
Routing returns a typed `NavigationRoute`; Dijkstra is used because application
portals may be cheaper than their geometric distance and would make a Euclidean
heuristic inadmissible. Automatic construction from adjacent bounds remains a
convenience for manually registered volumes and for the unloaded descriptor
catalog. The loaded streaming world instead resolves serialized boundary-voxel
connections into exact directed portals and publishes them with its volumes in
one immutable generation. Missing boundary metadata therefore means
disconnected chunks rather than an invented geometric transition. Boundary
faces, traversability and the configured maximum gap are validated before the
new loaded world becomes visible.

The batch builder replaces the former pairwise boundary helper. This matters for
a chunk with two or more neighbours: candidate portals are accumulated and
ranked once per source voxel, so preparing the right neighbour cannot erase the
already prepared left neighbour. Boundary faces are indexed by orientation in a
private world-space hash grid before the exact face, source-volume gap and
traversability checks. The exact-candidate stage is distributed in bounded
batches; each source voxel is still ranked independently, so worker completion
order cannot affect the archive. Automatic mode also limits concurrency for
small inputs instead of starting idle threads. Builds with one and multiple
workers are covered by a byte-for-byte serialization test, and allocation or
worker-start failures preserve the transactional contract.

On five 32-chunk Debug runs, the spatial index reduced median baking
from the 65.24 ms pre-index baseline to 47.93 ms (1.36x) while testing 6,200 of
3,211,264 possible directed pairs, a 99.8% broad-phase rejection rate. On five
256-chunk WSL Release runs, the single-worker median is 58.28 ms and automatic
16-worker baking is 21.05 ms, a 2.77x speedup, for 14,336 boundary voxels and
24,480 connections after testing the same 51,000 of 205,520,896 possible pairs.
The builder reports its effective worker, bucket and candidate counts so
regressions remain diagnosable independently of machine timing.

Incremental baking is benchmarked against a byte-checked complete rebuild of
the same resulting world. On five 256-chunk WSL Release runs, replacing the
middle chunk evaluated 5 chunks, rebuilt 3, reused 253 and tested 800
candidates. Its median was 1.703 ms versus 23.068 ms for the complete rebuild,
a 13.7x speedup. Tests also move a chunk to a different neighbourhood, exercise
candidates previously hidden by top-N truncation and require the incremental
and complete archives to remain byte-for-byte identical.

Immutable world states use the graph for loaded volumes, while streaming exposes
`routeRegisteredChunks()` for the distinct catalog of registered, potentially
unloaded chunks. The path coordinator consumes the same route instead of
reimplementing graph search or AABB portal selection. Composed paths retain each
traversed portal, its final entry-point index, its application data and its
additional cost. The streaming catalog is no longer exposed as another mutable
world API.

New volume, chunk and world archives now write the RGN magics
`RGNVOL01`, `RGNCHK01` and `RGNWLD01`. Historical headers remain accepted only
by compatibility readers; they are never emitted for newly serialized data.
All codecs share one bounded little-endian reader/writer in the internal
persistence module rather than duplicating primitive binary parsing.

`VolumeRegistry` publishes one immutable `WorldState` per structural
generation. The volume list, revision metadata, ID lookup, spatial BVH and
connectivity graph are built together and become visible through one atomic
pointer swap. Multi-volume batches are validated completely before that swap,
so loading or unloading a chunk advances one generation without exposing a
partial chunk. Readers never combine independently locked registries. Snapshot
lookups are available through `volume(id)` and `volumeAt(position)` without
exposing mutable volume ownership.

`publishWorld()` is the full-state transaction used when a caller already owns
explicit topology. Validation of volume identities, portal endpoints and
direction happens before publication; failure leaves the current generation
untouched. Snapshots preserve whether the live world used explicit topology and
never regenerate AABB links behind the caller's back.

Across six runs of the dedicated 128-volume Release benchmark, median
transactional publication was 49.9 microseconds versus 3.42 milliseconds for
128 progressive publications, a 68.5x reduction. Median allocation-free spatial
lookup was 91.2 nanoseconds and full immutable capture was 121 microseconds on
the reference WSL run from 2026-08-29. Publication includes rebuilding all
immutable indexes and the connectivity graph; query-side reads acquire no
registry-wide mutex.

## Streaming, kinematics and simulation

`NavigationStreamingSystem` registers lazy chunk loaders and loads or unloads
them around `NavigationInvoker` positions with separate load/unload radii.
Loaded chunks feed the same `VolumeRegistry` through atomic batch publication;
no second volume or ID registry exists. Its registry view is read-only to
callers, so streaming updates cannot be bypassed by an external mutation.

On the reference 2026-08-29 WSL Release run, five executions of a 256-volume,
255-portal explicit world produced medians of 0.217 ms for atomic publication,
0.174 ms for immutable capture and 5.38 ms for one path traversing every
portal.

For constrained agents, select `SearchAlgorithm::kinematicAStar` and configure
`initialDirection`, `minimumTurningRadius`, `allowReverse` and
`reverseCostMultiplier`. Orientation is part of the searched state lattice and
remains distinct from movement direction on reverse segments.

The native simulator generates deterministic obstacle terrain and exercises
snapshot queries plus crowd steering:

```sh
cmake --preset native-performance
cmake --build --preset native-performance
./build/native-performance/native/tools/rgn.simulator \
  --agents 128 --steps 100 --seed 42
```

The denser simulator is intentionally a stress case: timed-out paths are
reported instead of silently overrunning their runtime budget.

Imported-source attribution and licences are centralized in
[`third_party.md`](third_party.md). [`plan.md`](plan.md) and
[`development_plan.md`](development_plan.md) define the longer roadmap.

Commits follow Conventional Commits. Breaking API changes use `!`.

Trajectory smoothing now composes explicit curve algorithms (cubic Hermite, centripetal Catmull–Rom, natural cubic spline or polyline) with optional coordinate search or gradient descent. The same settings reach C++, C, Java and Navigation Studio. See [algorithms, chaining examples and limits](docs/smoothing_algorithms.md).

Le SDK propose aussi un [suivi sans locomotion](docs/navigation_observation.md) :
`noLocomotion()` par agent, positions observées et recalcul après déviation, en C++/C/Java.
