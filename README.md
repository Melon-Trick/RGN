# Nav3D — standalone 3D navigation stack

This repository starts from the real `darbycostello/Nav3D` codebase and ports its
Sparse Voxel Octree navigation core to portable C++20. It is not an Unreal Engine
project: the plugin module, editor integration, Blueprint layer, actors, generated
assets and Unreal binaries have been removed.

The Unreal-independent port is complete for the Nav3D algorithm set that formed
the migration baseline. No Unreal compatibility layer, generated header or engine
container is required by the product.

## Current working baseline

- Triangle rasterization into a Morton-indexed Sparse Voxel Octree with Nav3D's
  4×4×4 leaf occupancy masks and power-of-two navigation bounds.
- Dynamic occupancy updates, bounded binary serialization, closest-free queries,
  voxel DDA raycasts and cone casts.
- A*, Theta* and Lazy Theta* with explicit budgets, path projection, shortcutting
  and collision-checked Catmull-Rom smoothing.
- Multi-volume coordination and tactical region/visibility reasoning.
- Integrated avoidance and ground modules built from pinned RVO2-3D and
  Recast/Detour sources; no submodules or network download during the build.
- One consumer target, `Nav3D::Nav3D`, and one umbrella header,
  `<nav3d/nav3d.hpp>`. Internal module targets are implementation details.
- Public-contract tests for geometry/SVO, pathfinding, tactical/multi-volume,
  avoidance and ground rasterization.

## Build

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Optional components can be disabled at configure time:

```sh
cmake -S . -B build -DNAV3D_ENABLE_AVOIDANCE=OFF -DNAV3D_ENABLE_GROUND=OFF
```

## Repository layout

```text
include/nav3d/       stable API and single umbrella header
src/                 portable Nav3D implementation
modules/avoidance/   integrated 3D multi-agent avoidance
modules/ground/      integrated ground navigation
modules/spatial/     integrated spatial primitives
cmake/               build composition
tests/               public-contract and internal-module tests
```

`include/nav3d` replaces the ambiguous `Public` directory. Code outside this
directory is not part of the supported API, even when its source is present in the
repository.

## Project direction

- [`plan.md`](plan.md) defines the target stack and feature priorities.
- [`development_plan.md`](development_plan.md) defines implementation order,
  quality gates, architecture rules and the Conventional Commits workflow.
- [`MIGRATION.md`](MIGRATION.md) records what was removed, imported and still has
  to be ported from Nav3D.

## Git convention

Use Conventional Commits: `feat:`, `fix:`, `refactor:`, `test:`, `docs:`,
`build:`, `ci:`, `perf:` and `chore:`. Keep commits focused and do not mix a
mechanical Unreal-type removal with behavioural changes.

## Origin and licence

The repository history and `origin` still point to
[`darbycostello/Nav3D`](https://github.com/darbycostello/Nav3D). See the root
[`LICENSE`](LICENSE) and each imported project's licence before redistribution.
