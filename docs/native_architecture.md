# Native architecture

The target five-package pipeline and the migration rules for high-quality routes are specified in
[`navigation_quality_pipeline.md`](navigation_quality_pipeline.md). The compiled modules below are
the current physical dependency graph; they will converge toward those five ownership boundaries
without a flag-day rewrite.

The native library is a modular monolith: consumers link one product, while implementation
boundaries remain independently compiled and mechanically enforced. The architecture is declared
once in `native/cmake/modules.cmake`; configuration generates `native_module_graph.dot` from those
same declarations.

## Dependency direction

```text
Foundation
    ↑
World (geometry, spatial storage, SVO, topology)
    ↑
Planning (queries, search, semantics, tactics, trajectories)
    ↑
Providers / Observability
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

- Every first-level namespace below `include`, `internal` and `src/navigation` has exactly one
  owner. Adding an unowned package fails CMake configuration.
- Every direct native include must target the same module or a declared lower module.
- The declared dependency graph must remain acyclic.
- Object targets link their declared dependencies, so the IDE, analyzer and build graph agree.
- Public headers cannot include private headers.
- New implementation files are limited to 600 lines. Legacy numerical kernels have decreasing
  ratchets and cannot grow.
- Compatibility forwarding headers must carry `BTS_MODULE_COMPATIBILITY_FORWARD` and contain one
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

| Layer | Owns | Does not own |
| --- | --- | --- |
| Native kernel | world-independent navigation algorithms, routes, trajectories, movement-controller state, generic progress/stall classification and recovery diagnostics | host controls, camera, rendering or Minecraft block semantics |
| C ABI | versioned plain-data transport, opaque handles, explicit lifetimes and error reporting | navigation decisions or duplicated state machines |
| Java binding | typed marshalling, native resource ownership and immutable facade values | pathfinding/following policy or host-specific behavior |
| Minecraft common modules | conversion to Minecraft-neutral contracts, executable movement primitives and checks that depend on Minecraft physics | generic route search or generic progress classification |
| Fabric adapter | block/world capture, event hookup, key actuation, camera and rendering backends, composition root | reusable navigation policy |

For example, failure to advance along a native route is detected by `NavigationProgressMonitor` in
the kernel and exposed unchanged through the C ABI and Java binding. Leaving the corridor produced
from Minecraft walk, jump and fall primitives remains a Minecraft responsibility because it depends
on the host collision model. Both checks are debounced, but they measure different facts and must not
be merged or independently reimplemented across layers.
