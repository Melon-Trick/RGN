# BeyondTheStars

BeyondTheStars is a single, engine-agnostic C++20 navigation stack. Volumetric
navigation, surface navigation, ground navmeshes, multi-domain routing, local
avoidance, tactical reasoning and directional movement all compile into one
library and share one API.

There is no Unreal Engine dependency, nested Git repository, submodule or
build-time download.

## Capabilities

- Sparse 3D occupancy with dynamic updates, chunking and bounded persistence.
- Independent A*, Theta* and Lazy Theta* searches.
- Multi-volume and multi-domain routing with typed transitions.
- Navigation on floors, walls and ceilings with arbitrary gravity directions.
- Capability-aware agents for walking, flying, swimming, climbing and vents.
- Acceleration-bounded path following with direction, velocity, facing and up
  vectors.
- Multi-agent local avoidance constrained to navigable space.
- Ground-navmesh construction and queries.
- Raycasts, cone casts, tactical regions, visibility and semantic costs.

## Architecture

All product code lives under one root:

```text
BeyondTheStars/
├── Include/BeyondTheStars/Navigation/  canonical public headers
├── Internal/BeyondTheStars/Navigation/ private implementation headers
├── Source/Navigation/                  matching C++ implementation
├── API/beyond_the_stars/               compatibility entry points
├── Avoidance/Reciprocal/               integrated avoidance implementation
├── Ground/NavMesh/                     integrated ground implementation
├── Spatial/Indexing/                    integrated spatial indexing
├── Tests/                               contracts and package consumer
└── CMake/                               build and package configuration
```

Headers and implementations are always separated. Consumers use one target,
`BeyondTheStars::BeyondTheStars`, and one canonical umbrella header:

```cpp
#include <BeyondTheStars/Navigation/Navigation.h>
```

The public namespace is `beyond_the_stars`.

## Build and test

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

The optional navigation domains remain part of the same library target:

```sh
cmake -S . -B build \
  -DBEYONDTHESTARS_ENABLE_AVOIDANCE=ON \
  -DBEYONDTHESTARS_ENABLE_GROUND=ON
```

## Source-tree integration

```cmake
add_subdirectory(path/to/BeyondTheStars)
target_link_libraries(your_target PRIVATE BeyondTheStars::BeyondTheStars)
```

## Capability-driven movement

```cpp
NavigationAgentProfile agent;
agent.capabilities = capabilityBit(NavCapability::walk) |
                     capabilityBit(NavCapability::fly) |
                     capabilityBit(NavCapability::changeGravity);
agent.moveOnlyInFacingDirection = true;

UnifiedNavigationQuery query{start, goal, agent};
const auto route = navigation.findPath(query);

MovementController movement(agent);
movement.setPath(route.query.path);
const MovementCommand command = movement.update(state, deltaTime);
```

`desiredVelocity` is the preferred velocity sent to local avoidance. The host
application applies the final collision-free velocity to its movement or
physics layer.

## Installed-package integration

```sh
cmake --install build --prefix /your/prefix
```

```cmake
find_package(BeyondTheStars CONFIG REQUIRED)
target_link_libraries(your_target PRIVATE BeyondTheStars::BeyondTheStars)
```

Imported-source attribution and licence details are centralized in
[`THIRD_PARTY.md`](THIRD_PARTY.md). [`plan.md`](plan.md) and
[`development_plan.md`](development_plan.md) define the roadmap.

## Git convention

Commits use Conventional Commits: `feat:`, `fix:`, `refactor:`, `test:`,
`docs:`, `build:`, `ci:`, `perf:` and `chore:`. Breaking API changes use `!`.
