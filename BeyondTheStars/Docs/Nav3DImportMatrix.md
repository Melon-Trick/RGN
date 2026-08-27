# Nav3D v2.0 complete import matrix

## Baseline

- Repository: `https://github.com/darbycostello/Nav3D.git`
- Commit: `e678569`
- Upstream tree audited: `Source/Nav3D`
- Upstream files: 76
- Upstream lines in that tree: 25,693
- Unreal-specific symbol occurrences measured: 1,894
- BeyondTheStars-owned C++ before this audit: 2,099 lines

The previous implementation was a compact behavioural prototype. It was not a
complete Nav3D port. This matrix is now the blocking checklist: extensions stay
disabled by default until every `PORT` or `REPLACE` row has implementation and
parity tests.

## Status vocabulary

- `PORT`: preserve the responsibility in an engine-agnostic source/header pair.
- `REPLACE`: preserve behaviour through a portable contract, not an Unreal type.
- `TEST`: migrate the scenario into deterministic tests.
- `REMOVE`: pure Unreal build, actor, reflection or rendering integration.
- `DOC`: preserve as project documentation and provenance.

## Runtime data and generation

| Upstream files | Action | Portable responsibility | State |
|---|---|---|---|
| `Private/Nav3DData.cpp`, `Public/Nav3DData.h` | PORT | SVO data, nodes, serialization, adjacency and spatial queries | implemented and mirrored |
| `Private/Nav3DDataChunk.cpp`, `Public/Nav3DDataChunk.h` | PORT | chunk storage, coordinates, boundary voxels, bounded persistence and local volume ownership | implemented and mirrored |
| `Private/Nav3DDataGenerator.cpp`, `Public/Nav3DDataGenerator.h` | PORT | geometry ingestion, voxel/SVO generation and generation budgets | implemented and mirrored |
| `Private/Nav3DDynamicOcclusion.cpp`, `Public/Nav3DDynamicOcclusion.h` | PORT | local dynamic occupancy updates and coherent revisions | implemented and mirrored |
| `Private/Nav3DSettings.cpp`, `Public/Nav3DSettings.h` | PORT | portable construction and query settings | implemented and mirrored |
| `Private/Nav3DTypes.cpp`, `Public/Nav3DTypes.h` | PORT | node addresses, coordinates, regions, portals and result types | implemented and mirrored |
| `Private/Nav3DUtils.cpp`, `Public/Nav3DUtils.h` | PORT | Morton, bounds, coordinate and neighbourhood utilities | implemented and mirrored |
| `Private/Nav3DVolumeIDSystem.cpp`, `Public/Nav3DVolumeIDSystem.h` | PORT | stable volume identity allocation | implemented and mirrored |
| `Private/Nav3DVolumeNavigationData.cpp`, `Public/Nav3DVolumeNavigationData.h` | PORT | chunked volume ownership, streaming and volume-level queries | implemented and mirrored |
| `Private/TriBoxOverlap.cpp`, `Public/TriBoxOverlap.h` | PORT | triangle/AABB overlap | implemented and mirrored |
| `Private/VolumeRegionMatrix.cpp` | PORT | region relation matrix | implemented and mirrored |

## Pathfinding

| Upstream files | Action | Portable responsibility | State |
|---|---|---|---|
| `Private/Pathfinding/Core/INav3DPathFinder.cpp`, `Public/Pathfinding/Core/INav3DPathfinder.h` | PORT | common search interface | implemented and mirrored |
| `Private/Pathfinding/Core/Nav3DPath.cpp`, `Public/Pathfinding/Core/Nav3DPath.h` | PORT | stable path value object | implemented and mirrored |
| `Private/Pathfinding/Core/Nav3DPathCoordinator.cpp`, `Public/Pathfinding/Core/Nav3DPathCoordinator.h` | PORT | cross-volume query coordination | implemented and mirrored |
| `Private/Pathfinding/Core/Nav3DPathLibrary.cpp`, `Public/Pathfinding/Core/Nav3DPathLibrary.h` | REPLACE | engine-free convenience API | implemented and mirrored |
| `Private/Pathfinding/Core/Nav3DVolumePathfinder.cpp`, `Public/Pathfinding/Core/Nav3DVolumePathfinder.h` | PORT | query lifecycle, projection, reconstruction and budgets | implemented and mirrored |
| `Public/Pathfinding/Core/Nav3DPathingTypes.h` | PORT | query/result/filter types | implemented and mirrored |
| `Private/Pathfinding/Search/Nav3DAStar.cpp`, `Public/Pathfinding/Search/Nav3DAStar.h` | PORT | independent A* implementation | implemented and mirrored |
| `Private/Pathfinding/Search/Nav3DThetaStar.cpp`, `Public/Pathfinding/Search/Nav3DThetaStar.h` | PORT | independent Theta* implementation | implemented and mirrored |
| `Private/Pathfinding/Search/Nav3DLazyThetaStar.cpp`, `Public/Pathfinding/Search/Nav3DLazyThetaStar.h` | PORT | independent Lazy Theta* implementation | implemented and mirrored |
| `Private/Pathfinding/Search/Nav3DPathHeuristicCalculator.cpp`, `Public/Pathfinding/Search/Nav3DPathHeuristicCalculator.h` | PORT | replaceable heuristic calculation | implemented and mirrored |
| `Private/Pathfinding/Search/Nav3DPathTraversalCostCalculator.cpp`, `Public/Pathfinding/Search/Nav3DPathTraversalCostCalculator.h` | PORT | replaceable traversal costs | implemented and mirrored |
| `Private/Pathfinding/Search/Nav3DQueryFilter.cpp`, `Public/Pathfinding/Search/Nav3DQueryFilter.h` | PORT | query filtering contract | implemented and mirrored |
| `Private/Pathfinding/Utils/Nav3DPathSmoothing.cpp`, `Public/Pathfinding/Utils/Nav3DPathSmoothing.h` | PORT | collision-checked shortcut and smoothing | implemented and mirrored |

## Raycasting and tactical navigation

| Upstream files | Action | Portable responsibility | State |
|---|---|---|---|
| `Private/Raycasting/Nav3DRaycaster.cpp`, `Public/Raycasting/Nav3DRaycaster.h` | PORT | single-volume SVO traversal | implemented and mirrored |
| `Private/Raycasting/Nav3DMultiChunkRaycaster.cpp`, `Public/Raycasting/Nav3DMultiChunkRaycaster.h` | PORT | chunk-boundary ray continuation | implemented and mirrored |
| `Private/Raycasting/Nav3DMultiChunkConeCaster.cpp`, `Public/Raycasting/Nav3DMultiChunkConeCaster.h` | PORT | bounded multi-chunk cone traversal | implemented and mirrored |
| `Private/Tactical/Nav3DTacticalDataConverter.cpp`, `Public/Tactical/Nav3DTacticalDataConverter.h` | PORT | SVO-to-tactical-region conversion | implemented and mirrored |
| `Private/Tactical/Nav3DTacticalReasoning.cpp`, `Public/Tactical/Nav3DTacticalReasoning.h` | PORT | visibility, reachability and position selection | implemented and mirrored |

## Unreal shells to replace or remove

| Upstream files | Action | Reason / portable replacement | State |
|---|---|---|---|
| `Nav3D.Build.cs` | REMOVE | Unreal Build Tool; replaced by CMake | done |
| `Private/Nav3D.cpp`, `Public/Nav3D.h` | REPLACE | Unreal module entry; replaced by library umbrella | implemented and mirrored |
| `Private/Nav3DBoundsVolume.cpp`, `Public/Nav3DBoundsVolume.h` | REPLACE | actor volume; replace with plain bounds descriptor | implemented and mirrored |
| `Private/Nav3DDataChunkActor.cpp`, `Public/Nav3DDataChunkActor.h` | REMOVE | actor/World Partition shell; chunk data itself is ported | done |
| `Private/Nav3DNavDataRenderingComponent.cpp`, `Public/Nav3DNavDataRenderingComponent.h` | REMOVE | Unreal rendering component; later portable debug primitives | done |
| `Private/Nav3DWorldSubsystem.cpp`, `Public/Nav3DWorldSubsystem.h` | REPLACE | world subsystem; replace with explicit registry/service ownership | implemented and mirrored |
| `Private/Pathfinding/Core/Nav3DPathLibrary.cpp`, `Public/Pathfinding/Core/Nav3DPathLibrary.h` | REPLACE | Blueprint helper; portable convenience functions | implemented and mirrored |
| `Private/Pathfinding/Utils/Nav3DPathTestRenderingComponent.cpp`, `Public/Pathfinding/Utils/Nav3DPathTestRenderingComponent.h` | REMOVE | Unreal debug renderer | done |

## Tests and fixtures to migrate

| Upstream files | Action | Portable replacement | State |
|---|---|---|---|
| `Private/Pathfinding/Core/Nav3DPathTest.cpp`, `Public/Pathfinding/Core/Nav3DPathTest.h` | TEST | deterministic algorithm and path tests | implemented and mirrored |
| `Private/Raycasting/Nav3DRaycasterTest.cpp`, `Public/Raycasting/Nav3DRaycasterTest.h` | TEST | traversal, boundary and obstruction tests | implemented and mirrored |
| `Private/Tests/Nav3DTestVolume.cpp`, `Public/Tests/Nav3DTestVolume.h` | TEST | synthetic geometry/volume fixture | implemented and mirrored |
| `Source/Nav3D/README.md` | DOC | preserve architecture notes with migration annotations | pending |

## Required portable layout

Headers and implementation files remain separate and mirror each other:

```text
BeyondTheStars/
├── Include/BeyondTheStars/Nav3D/
│   ├── Nav3DData.h
│   ├── Nav3DDataChunk.h
│   ├── Pathfinding/
│   ├── Raycasting/
│   └── Tactical/
└── Source/Nav3D/
    ├── Nav3DData.cpp
    ├── Nav3DDataChunk.cpp
    ├── Pathfinding/
    ├── Raycasting/
    └── Tactical/
```

Pure Unreal files are not copied into the portable product. Their removal is
explicitly accounted for above; no algorithmic file may disappear behind the
label “Unreal”.

## Nav3D parity gate

The Nav3D base is complete only when:

1. every `PORT` row has a mirrored header/source pair or a documented header-only reason;
2. every `REPLACE` row has an engine-agnostic behavioural equivalent;
3. chunking, dynamic updates, multi-volume raycasting, tactical conversion and
   all three searches have deterministic parity tests;
4. no RVO2-3D or Recast source is needed to compile or test the Nav3D target;
5. Linux, Windows and sanitizer builds pass with extensions disabled;
6. only after those gates may extension defaults be reconsidered.
