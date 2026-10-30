# Native architecture

The cross-feature extension rule and current contract inventory are documented in
[`extensibility_audit.md`](extensibility_audit.md) after the ARCH-001 migration. This applies to all
subsystems and their C++/C/Java consumers, not only navigation-domain providers.

The target five-package pipeline and the migration rules for high-quality routes are specified in
[`strat.md`](../strat.md). The compiled modules below are
the current compilation dependency graph; they enforce those ownership boundaries through declared package ownership.

### Physical migration status

The C transport now has feature subpackages under `modules/rgn-engine/src/ffi` and matching
private headers under `modules/rgn-engine/internal/rgn/ffi`. Its shared ownership,
bounded-copy and execution-control helpers live under `ffi/framework`. See the
[FFI guide](../modules/rgn-engine/src/ffi/readme.md) and [framework map](frameworks.md).
The exported C header, symbols and module ownership are unchanged. Configuration
rejects flat FFI implementation/header files and reintroduction of the retired
central handle header. Handles belong to feature-owned headers; converters declare
their own contracts. Version/dispatch cannot import feature details, and the generic
transport/ownership headers cannot depend on Engine or feature handles.

Geometry ingestion and spatial primitives now live in `world/geometry` and `world/spatial`, across
public headers, private headers and implementation files. These packages remain compiled by
`rgn_world`; their algorithm and C ABI contracts are unchanged. C++ consumers must use the new
include paths: the old paths have no forwarding headers.

The movement pipeline now lives in `motion/{trajectory,following,control,agent,actions,models}` and
is compiled by `rgn_motion`. The optional avoidance backend lives in `motion/avoidance`, still
compiled by its feature-owned targets. Planning no longer owns following or trajectories; Runtime
owns session lifecycles, not movement algorithms. Lower modules cannot include Motion. Old movement
paths are rejected at configuration time, even when their former parent package still exists.
Planning, World and Engine own their corresponding physical packages. Navigation
retains domain representation, generation and adapters; shared query contracts belong
to Planning. Configuration rejects retired package paths and undeclared dependencies.

The `rgn.package-ownership` CTest runs positive and negative configurations through
the production validator. The standalone `modules/rgn-engine/tests/cmake/sdk_consumer` project exercises
the installed public World/Motion API: configure it with `CMAKE_PREFIX_PATH` pointing to a fresh
SDK installation, build it and run its CTest. It deliberately has no repository include directories.

The native library is a modular monolith: consumers link one product, while implementation
boundaries remain independently compiled and mechanically enforced. The architecture is declared
once in `modules/rgn-engine/cmake/modules.cmake`; configuration generates `native_module_graph.dot` from those
same declarations.

## Dependency direction

```text
Foundation
    ↑
World (geometry, spatial storage, SVO, topology)
    ↑
Planning (queries, search, semantics, tactics)
    ↑
Providers / Observability
    ↑
Motion (trajectory, following, controls, actions, models)
    ↑
Runtime
    ↑
Registry / Plugins
    ↑
Engine
    ↑
C API
```

Ground and Avoidance are optional algorithm backends. Ground may depend on Foundation, World,
Planning and Provider contracts. Avoidance may depend on Foundation and World. Neither backend may
reach into Runtime, Registry or Engine. SVO ownership stays in World; Engine composes it through a
provider rather than importing hierarchy internals.

## Boundary rules

- Apply the five semantic composition contracts in
  [CODE_REVIEW.md](../CODE_REVIEW.md#composition-par-cinq-contrats): Intent,
  Candidate, Certificate, Admission and ExecutionAuthority. Map them to existing
  owners instead of adding a parallel Engine. Group orchestration composes
  individual services; CBS remains a coordination strategy. The
  [global pipeline](sdk_development.md#pipeline-globale-de-navigation-multi-agent)
  distinguishes operation order from module dependencies and records current gaps.
- Every physical package below `include/rgn`, `internal/rgn` and `src`
  resolves to an explicit module owner. Ownership uses complete relative package paths and their
  nearest declared ancestor, not a hardcoded `navigation/*` prefix. Adding an unowned package fails
  CMake configuration; the two public navigation umbrella headers are exact exceptions.
- Every direct native include must target the same module or a declared lower module.
- The declared dependency graph must remain acyclic.
- Object targets link their declared dependencies, so the IDE, analyzer and build graph agree.
- Public headers cannot include private headers.
- New implementation files are limited to 600 lines. Legacy numerical kernels have decreasing
  ratchets and cannot grow.
- Compatibility forwarding headers must carry `RGN_MODULE_COMPATIBILITY_FORWARD` and contain one
  native include only. They preserve source compatibility without weakening the implementation
  graph.

## Change protocol

1. Put a type in the lowest module that owns its meaning, not where it is first consumed.
2. Put extension interfaces beside their producer; adapters and observers depend inward on those
   interfaces.
3. Add a dependency only when the lower module represents a stable capability. Never add a reverse
   edge to avoid moving a misplaced type.
4. Register every translation unit explicitly and keep optional backends behind feature ownership.
5. Validate both minimal and full configurations after changing a boundary.

This policy keeps internal implementation replaceable while the C ABI and supported C++ facade can
evolve under their documented compatibility contracts.

## Host integration boundary

The language boundary does not move navigation policy out of the kernel:

The kernel consumes geometry, navigation domains and agent capabilities rather than game-specific
world objects. Each host translates its world representation and observed movement limits into
these contracts. A regression captured in an application may motivate a native correction, but that
correction must express a reusable geometric or navigation invariant; block identities, vanilla
physics rules and input handling belong to the platform adapter. Independence from a host is not
proof that every generated action is executable under arbitrary physics: that validation remains
part of the host's integration contract.

| Layer | Owns | Does not own |
| --- | --- | --- |
| Native kernel | world-independent navigation algorithms, routes, trajectories, movement-controller state, generic progress/stall classification and recovery diagnostics | host controls, camera, rendering or application-specific world semantics |
| C ABI | versioned plain-data transport, opaque handles, explicit lifetimes and error reporting | navigation decisions or duplicated state machines |
| Java binding | typed marshalling, native resource ownership and immutable facade values | pathfinding/following policy or host-specific behavior |
| Host application | world/physics conversion, observations, physical action acknowledgements, actuation and rendering | generic route search, route rewriting or generic progress classification |

For example, failure to advance along a native route is detected by `NavigationProgressMonitor` in
the kernel and exposed unchanged through the C ABI and Java binding. The application supplies fresh observations and applies the returned commands.
The native action system owns timeout and validates completion against the observed
agent state. Headless action tests do not establish full contact physics.
