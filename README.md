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
- Acceleration-bounded 3D path following with look-ahead and endpoint slowdown.
- Dynamic route recovery with local validation, partial path repair and bounded
  full replanning when a volume revision invalidates the active route.
- Independent semantic areas for doors, stairs, water, roads, air, vents,
  cover, danger and restrictions, with priority, actions and traversal costs.
- A shared `INavigationProvider` contract implemented by volumetric Nav3D and
  a complete Recast/Detour ground-navmesh builder/query provider.
- A bounded multi-domain planner that joins provider-local paths through a
  stable transition graph, preserving domain segments and typed actions such
  as climbing, swimming, opening doors and entering vents.
- Capability-driven provider selection and vector movement commands carrying
  desired direction, velocity, acceleration, facing and up vectors.
- Portable arbitrary-surface navigation across linked floor, wall and ceiling
  triangles, with gravity-normal constraints and localized patch updates.
- Voxel raycasts, cone casts, tactical regions, visibility and position scoring.
- The Nav3D parity matrix is complete. RVO2-3D avoidance and Recast/Detour
  ground navigation are integrated as opt-in domains of the same library.
- No Unreal dependency, nested Git repository, submodule or build-time download.

## One root, one API

All product code lives under `BeyondTheStars/`:

```text
BeyondTheStars/
├── Include/BeyondTheStars/     canonical public C++ API
├── Source/Nav3D/               unified portable implementation
│   ├── Providers/                cross-domain path composition
│   └── Surface/                  wall and ceiling navigation
├── API/beyond_the_stars/       compatibility forwarding headers
├── Avoidance/RVO2/             integrated RVO2-3D snapshot
├── Ground/Recast/              integrated Recast/Detour snapshot
├── Spatial/Morton/             integrated Morton primitives
├── Tests/                      contracts and external consumer
└── CMake/                      source manifest and package configuration
```

The only supported consumer target is `BeyondTheStars::BeyondTheStars`. The
canonical umbrella header is `<BeyondTheStars/Nav3D/Nav3D.h>`; the lowercase
headers remain compatibility forwarders. The public namespace is
`beyond_the_stars`.

## Build and test

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Domain extensions are disabled by default. They can be enabled explicitly
without changing the library target:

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
#include <BeyondTheStars/Nav3D/Nav3D.h>
```

## Capability-driven movement

`UnifiedNavigationSystem` selects compatible providers and transitions from a
`NavigationAgentProfile`. The resulting path feeds `Nav3DMovementController`,
which emits engine-agnostic directional vectors:

```cpp
NavigationAgentProfile agent;
agent.capabilities = capabilityBit(NavCapability::walk) |
                     capabilityBit(NavCapability::fly) |
                     capabilityBit(NavCapability::changeGravity);
agent.moveOnlyInFacingDirection = true;

UnifiedNavigationQuery query{start, goal, agent};
const auto route = navigation.findPath(query);

Nav3DMovementController movement(agent);
movement.setPath(route.query.path);
const Nav3DMovementCommand command = movement.update(state, deltaTime);
// command.desiredDirection / desiredVelocity / desiredAcceleration
// command.desiredForward / desiredUp
```

`desiredVelocity` is the preferred velocity sent to local avoidance. The host
application remains responsible for applying the final collision-free velocity
to its movement or physics layer.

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
