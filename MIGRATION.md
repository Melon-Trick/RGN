# Nav3D standalone migration record

## Provenance

- Upstream: `https://github.com/darbycostello/Nav3D.git`
- Starting branch: `v2.0`
- Starting commit: `e678569`
- Port branch: `feat/engine-agnostic-core`

The implementation is a behavioural source port of Nav3D. It preserves the
navigation model and algorithms while replacing Unreal ownership, reflection,
containers, math and world queries with explicit C++20 contracts.

## Removed engine integration

The `.uplugin`, module descriptors, editor module, Blueprint library, actors,
UObjects, world subsystem, rendering components, generated assets and compiled
Unreal binaries were removed. They are engine adapters rather than navigation
algorithms and remain recoverable from Git history.

No Unreal compatibility shim was introduced.

## Behavioural conversion map

| Nav3D upstream area | Standalone implementation |
|---|---|
| Fundamental vectors, bounds and triangle overlap | `math.hpp`, `math.cpp` |
| Node addresses, Morton helpers, 4×4×4 leaf masks, volume data | `svo.hpp`, `svo.cpp` |
| Geometry ingestion and voxel generation | `GeometryProvider`, `TriangleSoup`, `Volume::build` |
| Dynamic occlusion and volume revisions | `Volume::setOccupied` |
| SVO persistence | bounded `Volume::serialize` / `Volume::deserialize` |
| Voxel raycaster and traversal diagnostics | `Raycaster` |
| Multi-chunk cone caster | `castCone` |
| Query filters, cost and heuristic objects | value-type `QueryOptions` |
| A*, Theta* and Lazy Theta* | `Pathfinder` |
| Path object and Catmull-Rom smoothing | `Path`, `shortcut`, `smooth` |
| Volume IDs, coordinator and cross-volume paths | `VolumeId`, `NavigationSystem` |
| Region conversion, adjacency, visibility and ranking | `TacticalReasoning` |
| RVO2-3D integration | `AvoidanceSystem` |
| Recast heightfield integration | `GroundNavigation` |

The old porting inputs were deleted after this map compiled and passed its public
contract tests. Their exact source remains available in the upstream commit.

## Preserved Nav3D invariants

- Power-of-two cubic navigation bounds centred on the requested volume.
- Morton-indexed sparse occupancy hierarchy.
- 64-bit masks for 4×4×4 leaf subvoxels.
- Original 4/22/6 packed node-address layout with correct right-shift decoding.
- Six-, eighteen- or twenty-six-connected volumetric neighbourhoods.
- A*, Theta* and Lazy Theta* as distinct selectable algorithms.
- Direct line-of-sight shortcuts, multi-volume portals and tactical visibility.

## Corrected upstream defects

- Packed address decoding now shifts fields right and has boundary round-trip
  tests.
- Tactical region construction cannot receive a null volume-data pointer.
- Deserialization uses a versioned format and rejects excessive counts,
  coordinate overflow, duplicates and truncated input before allocation.
- Search uses a priority queue with stale-entry handling instead of a linear open
  set scan.
- Iteration and tactical enumeration limits are explicit query budgets, never
  silent hard stops.
- Parent-chain reconstruction detects cycles and missing records.
- Diagonal grid moves are collision checked, preventing corner cutting.
- Path and tactical results detect concurrent volume revisions.

## Integrated source modules

The following sources are internal Nav3D modules, not public APIs, submodules or
runtime downloads:

| Module | Upstream commit | Licence |
|---|---|---|
| `modules/avoidance/rvo3d` | `4211e0255f45109b27656681e8075b28008c8e22` | Apache-2.0 |
| `modules/ground/recast` | `9f4ce64458dfae86e1239c525ddc219c4e9e06f1` | zlib |
| `modules/spatial/morton` | inherited from Nav3D upstream | MIT |

Consumers link only `Nav3D::Nav3D` and include only `<nav3d/nav3d.hpp>`.
