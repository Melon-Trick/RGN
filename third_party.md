# Third-party notices

BeyondTheStars is distributed as one source tree and two public CMake products: the native C++
library and its stable C ABI. Private object modules enforce internal boundaries without becoming
consumer dependencies. The components below are integrated source, not public package dependencies,
submodules, nested repositories or runtime downloads.

## Foundation

BeyondTheStars started from the portable conversion of
[darbycostello/Nav3D](https://github.com/darbycostello/Nav3D), branch/tag `v2.0`,
commit `e678569` (MIT). Its sparse-volume algorithms, pathfinding responsibilities
and test scenarios were retained while Unreal Engine modules, reflection,
actors, assets, rendering components and generated glue were removed.

The current product-facing API, file names and architecture are owned by
BeyondTheStars. The upstream name is retained here for provenance and in
legally required notices or stable serialized-format markers only.

## Integrated kernel source

| Product area | Upstream | Revision | Licence |
|---|---|---|---|
| `navigation/avoidance/reciprocal` | [RVO2-3D](https://github.com/snape/RVO2-3D) | `4211e0255f45109b27656681e8075b28008c8e22` | Apache-2.0 |
| `navigation/clearance` | [OctoMap dynamicEDT3D](https://github.com/OctoMap/octomap/tree/v1.10.0/dynamicEDT3D) | `007a0b5b6e4d3bb6c54f2c65a12234e03adcd72f` | BSD-3-Clause |
| `navigation/ground` | [Recast Navigation](https://github.com/recastnavigation/recastnavigation) | `9f4ce64458dfae86e1239c525ddc219c4e9e06f1` | zlib |
| `navigation/spatial` | [libmorton](https://github.com/Forceflow/libmorton), inherited through the foundation snapshot | foundation revision above | MIT |

These implementations are private kernel source: they are built, profiled and evolved inside the
BeyondTheStars architecture rather than loaded as extension points. That technical ownership does
not alter source provenance. The corresponding licence texts are centralized in `native/licenses`. Installation is conditional:
a package receives only the notices for integrated source actually linked by its selected features.
Only the library code and currently required notices are
kept; upstream examples, demos, CI metadata, package files and nested `.git`
directories are not included.

A notice is deleted only after the last copied or derived source covered by it has been replaced and
the replacement's provenance has been reviewed. Rewriting file names, APIs or surrounding code does
not by itself remove an upstream licence obligation.

## Test-only infrastructure

The source-integrated validation laboratory under `test` is excluded from the
installed native package and from normal builds.

| Test area | Upstream | Revision | Licence |
|---|---|---|---|
| Independent rigid-body simulation | [Jolt Physics](https://github.com/jrouwe/JoltPhysics) | `v5.5.0` (`23dadd0e603f1b321142d4c74df07fce85064989`) | MIT |
| Live 3D telemetry and MCAP writing | [Foxglove SDK](https://github.com/foxglove/foxglove-sdk) | `sdk/v0.26.0` (`86ab07b03a1086055eaba38941f31fa7702af005`) | MIT |
| Scenario and summary JSON | [JSON for Modern C++](https://github.com/nlohmann/json) | `v3.12.0` (`55f93686c01528224f448c19128836e7df245f72`) | MIT |
| Local Rust/CMake bridge for Foxglove | [Corrosion](https://github.com/corrosion-rs/corrosion) | `v0.5.1` (`b1fab721655c5c4b1b08a083d3cd29f163af75d0`) | MIT |
| Native 3D viewer and timeline | [Rerun](https://github.com/rerun-io/rerun) | `0.31.1` | Apache-2.0 OR MIT |
| Rerun columnar serialization | [Apache Arrow](https://github.com/apache/arrow) | `18.0.0` | Apache-2.0 |

These directories are pinned source snapshots, not submodules or nested Git
repositories. Their upstream licence and notice files remain beside their
source. Foxglove's CMake and Cargo workspace manifests contain minimal
laboratory-only integration patches: unrelated upstream targets are disabled,
and the source-integrated Corrosion and JSON targets are reused. Foxglove's
transitive Rust dependencies are version-locked by its integrated `Cargo.lock`
and resolved by Cargo on the first laboratory build. The application-facing
laboratory code is under `test/lab`. Rerun is isolated under `tools/rerun`; its
pinned C++ SDK builds the upstream-pinned Arrow release on the first laboratory
build. Native viewer binaries are installed on demand by checksum-verified
scripts and are ignored by Git.

The clearance implementation is a modernized, product-native derivative of the
dynamicEDT3D propagation algorithm. It uses contiguous storage, bounded
integer arithmetic and exact center-to-voxel-surface distance. OctoMap itself,
its probabilistic map, ROS integration and viewer are not included.

## Build tooling

The Java SDK and Minecraft platform check in the official Gradle Wrapper 9.7.1 scripts and bootstrap
JAR so a clean checkout does not depend on a system Gradle installation. The
wrapper is distributed by the Gradle project under Apache-2.0; its licence is
stored beside the wrapper. The downloaded binary distribution is pinned to its
official SHA-256 checksum, and CI validates the checked-in wrapper JAR against
Gradle's official checksum registry. Gradle is build tooling and is not
packaged into the Java SDK artifacts or the native runtime.

The Minecraft platform compiles against Minecraft Java Edition 26.1 using
Fabric Loader 0.19.5, Fabric API 0.145.1+26.1 and the non-remapping Fabric Loom 1.17.20 plugin.
Minecraft is downloaded only into the developer/CI Gradle cache and is not
redistributed by this repository. Loader and API remain declared runtime mod
dependencies; Loom is build tooling. Their upstream licence metadata is
resolved with their pinned Maven artifacts.

### Avoidance attribution

The reciprocal-avoidance implementation retains the original 2008 copyright of the University
of North Carolina at Chapel Hill. Its original authors are Jur van den Berg,
Stephen J. Guy, Jamie Snape, Ming C. Lin and Dinesh Manocha. The upstream
project page is <https://gamma.cs.unc.edu/RVO2/> and its historical bug-report
contact is `geom@cs.unc.edu`. BeyondTheStars-modified files carry a compact
SPDX notice and an explicit modification statement; the complete Apache-2.0
text remains in `native/licenses/AVOIDANCE_LICENSE`.

## Design reference

The portable arbitrary-surface provider is an original C++20 implementation
informed by the section, edge-tile and oriented-normal model evaluated from
[darbycostello/TileNav](https://github.com/darbycostello/TileNav), commit
`e166d2fdc5c40ff654012d5d099d1b3c4c4e6420` (MIT). No Unreal source, generated
header, asset or module glue from that repository is vendored or compiled.
