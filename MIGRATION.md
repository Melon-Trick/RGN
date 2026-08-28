# Nav3D to BeyondTheStars migration record

## Exact base

- Upstream repository: `https://github.com/darbycostello/Nav3D.git`
- Upstream branch/tag: `v2.0`
- Starting commit: `e678569`
- Conversion branch: `feat/engine-agnostic-core`
- Final project/package name: `BeyondTheStars`

This is a source conversion based on the actual Nav3D Git history, not a new
project that merely depends on Nav3D. The SVO navigation invariants and algorithm
set were retained while Unreal ownership, reflection, containers, math, world
queries and build glue were replaced by explicit C++20 contracts.

## Removed engine layer

The `.uplugin`, Unreal module descriptors, editor module, Blueprint library,
actors, UObjects, world subsystem, renderer components, generated assets and
compiled engine binaries were removed. They remain recoverable from the upstream
Git history. No Unreal compatibility shim is present.

## 1:1 domain map

| Nav3D responsibility | BeyondTheStars location |
|---|---|
| Public navigation contracts | `BeyondTheStars/Include/BeyondTheStars/Nav3D/` |
| Vectors, bounds and triangle overlap | `Nav3DTypes.*`, `TriBoxOverlap.*` |
| Node addresses, Morton-backed SVO and 4×4×4 leaf masks | `Nav3DData.*` |
| Geometry ingestion and voxel generation | `GeometryProvider`, `TriangleSoup`, `Volume::build` |
| Dynamic occlusion and volume revisions | `Volume::setOccupied` |
| Versioned SVO persistence | `Volume::serialize`, `Volume::deserialize` |
| Voxel raycaster and multi-chunk cone casting | `Source/Nav3D/Raycasting/` |
| A* | `Source/Nav3D/Pathfinding/Search/Nav3DAStar.cpp` |
| Theta* | `Source/Nav3D/Pathfinding/Search/Nav3DThetaStar.cpp` |
| Lazy Theta* | `Source/Nav3D/Pathfinding/Search/Nav3DLazyThetaStar.cpp` |
| Search dispatch and shared records | `Source/Nav3D/Pathfinding/Core/`, `Search/` |
| Path reconstruction, smoothing and following | `Source/Nav3D/Pathfinding/` |
| Multi-volume coordination | `Nav3DPathCoordinator`, `Nav3DWorldSubsystem` |
| Tactical regions, visibility and ranking | `Source/Nav3D/Tactical/` |
| Semantic modifiers, actions and traversal costs | `Source/Nav3D/Semantic/` |
| Cross-domain path composition and typed transitions | `Source/Nav3D/Providers/` |
| Arbitrary floor, wall and ceiling navigation | `Source/Nav3D/Surface/` |
| Local multi-agent avoidance | `Source/Nav3D/Avoidance/Nav3DAvoidance.cpp` |
| Ground rasterization/navigation | `Source/Nav3D/Ground/RecastNavigationProvider.cpp` |

“1:1” here means that distinct upstream algorithmic responsibilities remain
distinct source units. It does not mean retaining Unreal files or Unreal types.

## Preserved invariants

- Power-of-two cubic navigation bounds centred on the requested volume.
- Morton-indexed sparse occupancy hierarchy.
- 64-bit masks for 4×4×4 leaf subvoxels.
- Original 4/22/6 packed node-address layout with right-shift decoding.
- Six-, eighteen- or twenty-six-connected volumetric neighbourhoods.
- Separate A*, Theta* and Lazy Theta* search loops.
- Direct line-of-sight shortcuts, multi-volume portals and tactical visibility.
- The `NAV3DSVO` serialization magic is retained for data compatibility; this is
  a file-format marker, not the package or project name.

## Hardening applied during conversion

- Packed-address boundary round-trip tests.
- Null-safe tactical region construction.
- Bounded deserialization with overflow, duplicate and truncation rejection.
- Priority queues with stale-entry handling.
- Explicit search and enumeration budgets.
- Parent-chain cycle and missing-record detection.
- Collision checks for diagonal grid moves.
- Collision-checked substitution of exact requested endpoints after voxel-path
  reconstruction.
- Bounded local/partial/full dynamic replanning with complete repaired-path
  validation before publication.
- Concurrent volume revision detection in path and tactical results.
- Stable-value copies before search-table growth, avoiding invalidated
  `unordered_map` references during A*/Theta* expansion.
- Fail-closed validation for non-finite path, ray, cone, tactical, navigation
  and avoidance inputs.
- An explicit Recast cell budget checked before heightfield allocation.
- One provider contract and `PathResult` representation shared by Nav3D SVO
  and full Recast/Detour navmesh queries.
- Stable provider and transition identifiers, bounded high-level expansion and
  one combined result carrying provider segments plus typed transition actions.
- Agent capability masks drive domain and transition selection; the movement
  controller emits bounded directional velocity, acceleration and orientation.
- Bounded surface graph construction, normal-angle constraints, endpoint
  projection and localized patch enable/disable revisions.

## Integrated source snapshots

These are source domains inside the single BeyondTheStars target, not public
dependencies, submodules or runtime downloads:

| Location | Upstream commit | Licence |
|---|---|---|
| `BeyondTheStars/Avoidance/RVO2` | `4211e0255f45109b27656681e8075b28008c8e22` | Apache-2.0 |
| `BeyondTheStars/Ground/Recast` | `9f4ce64458dfae86e1239c525ddc219c4e9e06f1` | zlib |
| `BeyondTheStars/Spatial/Morton` | inherited from Nav3D upstream | MIT |

Consumers link only `BeyondTheStars::BeyondTheStars`. New code includes headers
under `<BeyondTheStars/Nav3D/...>`; `<beyond_the_stars/...>` remains available
as a compatibility layer.
