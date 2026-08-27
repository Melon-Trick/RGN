# BeyondTheStars

BeyondTheStars is an engine-agnostic C++20 navigation stack built from the real
[`darbycostello/Nav3D`](https://github.com/darbycostello/Nav3D) `v2.0` codebase.
The Git history and `origin` still point to that repository. Unreal Engine code,
assets, generated files and module glue have been removed; the navigation model
has been converted to portable C++ and extended in one central product tree.

## What is integrated

- Nav3D-derived sparse voxel navigation with 4×4×4 leaf masks, Morton indexing,
  dynamic occupancy, bounded persistence and multi-volume coordination.
- Separate A*, Theta* and Lazy Theta* implementations, plus line-of-sight
  shortcutting and collision-checked Catmull-Rom smoothing.
- Voxel raycasts, cone casts, tactical regions, visibility and position scoring.
- Pinned RVO2-3D and Recast/Detour snapshots are present but remain opt-in until
  the complete Nav3D parity gate is satisfied.
- No Unreal dependency, nested Git repository, submodule or build-time download.

## One root, one API

All product code lives under `BeyondTheStars/`:

```text
BeyondTheStars/
├── API/beyond_the_stars/       public C++ API
├── Core/                       math, geometry and SVO
├── Pathfinding/                A*, Theta*, Lazy Theta* and path processing
├── Raycasting/                 voxel traversal and visibility
├── Tactical/                   regions and tactical scoring
├── Navigation/                 volume registry and cross-volume routing
├── Avoidance/RVO2/             integrated RVO2-3D snapshot
├── Ground/Recast/              integrated Recast/Detour snapshot
├── Spatial/Morton/             integrated Morton primitives
├── Tests/                      contracts and external consumer
└── CMake/                      source manifest and package configuration
```

The only supported consumer target is `BeyondTheStars::BeyondTheStars`. The
umbrella header is `<beyond_the_stars/beyond_the_stars.hpp>` and the public C++
namespace is `beyond_the_stars`.

## Build and test

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Post-Nav3D extensions are disabled by default. They can be enabled explicitly
without changing the API target:

```sh
cmake -S . -B build \
  -DBEYONDTHESTARS_ENABLE_AVOIDANCE=ON \
  -DBEYONDTHESTARS_ENABLE_GROUND=ON
```

## Integrate from the source tree

```cmake
add_subdirectory(path/to/BeyondTheStars)
target_link_libraries(your_target PRIVATE BeyondTheStars::BeyondTheStars)
```

```cpp
#include <beyond_the_stars/beyond_the_stars.hpp>
```

## Integrate as an installed package

```sh
cmake --install build --prefix /your/prefix
```

```cmake
find_package(BeyondTheStars CONFIG REQUIRED)
target_link_libraries(your_target PRIVATE BeyondTheStars::BeyondTheStars)
```

See [`MIGRATION.md`](MIGRATION.md) for the exact Nav3D conversion map and
[`BeyondTheStars/PROVENANCE.md`](BeyondTheStars/PROVENANCE.md) for imported source
commits and licences. [`plan.md`](plan.md) and
[`development_plan.md`](development_plan.md) define the remaining roadmap.

## Git convention

Commits use Conventional Commits: `feat:`, `fix:`, `refactor:`, `test:`,
`docs:`, `build:`, `ci:`, `perf:` and `chore:`. Breaking API changes use `!`.
