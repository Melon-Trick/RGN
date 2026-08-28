# BeyondTheStars

BeyondTheStars is an engine-agnostic navigation stack. The current repository
contains its C++20 implementation as the `native` package; language bindings may
be added later as sibling packages without changing the native API or layout.

Volumetric navigation, ground navigation, arbitrary surfaces, multi-domain
routing, tactical queries, local avoidance and directional movement compile
into one library. There is no Unreal Engine dependency, submodule, nested Git
repository or build-time download.

## Native package

```text
native/
├── include/BeyondTheStars/  installed public API
├── src/                     C++ implementations
├── internal/                private headers
├── backends/                integrated implementation details
│   ├── avoidance/
│   ├── distance/
│   ├── ground/
│   └── spatial/
├── tests/                   fixtures, integration tests and consumer test
└── cmake/                   source manifest and package configuration
```

Headers and implementations are separated. Test fixtures and backend headers
are never installed. The only public entry point and CMake target are:

```cpp
#include <BeyondTheStars/BeyondTheStars.h>
```

```cmake
target_link_libraries(your_target PRIVATE BeyondTheStars::Native)
```

The public namespace remains `beyond_the_stars`.

## Capabilities

- Sparse volumetric occupancy with chunking and dynamic updates.
- A*, Theta* and Lazy Theta* with bounded hierarchical guidance.
- Hard agent-radius validation and clearance-weighted safe routing.
- Incrementally propagated clearance gradients for wall-aware movement.
- Separate geometric length, weighted cost and minimum-clearance diagnostics.
- Multi-volume and multi-domain routing with capability-gated transitions.
- Navigation on floors, walls and ceilings with arbitrary gravity directions.
- Ground-navmesh construction and path queries.
- Acceleration-bounded path following and multi-agent local avoidance.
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
  -DBEYONDTHESTARS_NATIVE_ENABLE_AVOIDANCE=ON \
  -DBEYONDTHESTARS_NATIVE_ENABLE_GROUND=ON
```

The `native-minimal` preset validates the dependency-free volumetric core.

The clearance-field benchmark has a dedicated optimized preset. It reports
cold, warm and locally invalidated query costs as well as cache statistics:

```sh
cmake --preset native-benchmark
cmake --build --preset native-benchmark
./build/native-benchmark/native/benchmarks/beyond-the-stars.clearance-benchmark
```

For CLion, select the `native-dev` CMake preset and reload the CMake project.
All public, private and enabled-backend headers are registered on
`BeyondTheStars::Native`, so navigation and inspections work from every file.

## Source-tree integration

```cmake
add_subdirectory(path/to/BeyondTheStars)
target_link_libraries(your_target PRIVATE BeyondTheStars::Native)
```

## Installed-package integration

```sh
cmake --install build --prefix /your/prefix
```

```cmake
find_package(BeyondTheStars CONFIG REQUIRED)
target_link_libraries(your_target PRIVATE BeyondTheStars::Native)
```

## Clearance-aware pathfinding

```cpp
using namespace beyond_the_stars;

QueryOptions options;
options.agentRadius = 0.5F;
options.preferredClearance = 2.0F;
options.clearanceWeight = 8.0F;

const PathResult result = Pathfinder{}.find(volume, start, goal, options);
if (result) {
    const float length = result.path.length;
    const float weightedCost = result.path.cost;
    const float minimumClearance = result.path.minimumClearance;
}
```

`Volume::clearance()` is backed by a sparse, horizon-limited field. Samples are
created lazily in 4×4×4 tiles and accelerated by a bounded Euclidean propagation
layer when the configured voxel budget permits it. Static and dynamic occupancy
updates propagate locally; larger volumes retain the sparse exact fallback.
`clearanceGradient()` returns the direction of increasing free space for
wall-aware steering. `clearanceFieldStats()` exposes hit, miss, propagation,
sample and invalidation counters for profiling;
`clearClearanceFieldCache()` provides an explicit cold-start control for tools
and benchmarks.

Imported-source attribution and licences are centralized in
[`THIRD_PARTY.md`](THIRD_PARTY.md). [`plan.md`](plan.md) and
[`development_plan.md`](development_plan.md) define the longer roadmap.

Commits follow Conventional Commits. Breaking API changes use `!`.
