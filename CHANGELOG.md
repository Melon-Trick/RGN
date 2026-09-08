# Changelog

All notable product and public-interface changes are recorded here. The
project follows Semantic Versioning for product releases and versions its C ABI
independently as documented in `docs/api_stability.md`.

## 0.2.0 - Unreleased

### Changed

- Engine obstacle voxel sets and deferred removal nodes now retain shared memory admission
  until their storage is actually released, including cleanup after Engine destruction.
  `NavigationDynamicOcclusion::voxels()` returns `const OcclusionVoxelSet&`; C++ callers using
  the old concrete `std::unordered_set` type must use this alias or `const auto&` and rebuild.
  A constructor overload accepts a retention budget. C ABI layouts and Java are unchanged.

- Native Planning and Engine headers/implementations move to `planning/` and `engine/`.
  Search, core route contracts, post-processing, semantic and tactical policies remain grouped
  under Planning. Old include paths are removed without forwarding headers. C ABI layouts,
  symbols and Java packages are unchanged; installed C++ consumers must update includes.
- Ground traversal candidate arrays now grow with admitted candidates, capped by the configured
  reservoir limit. Attached-link output is allocated only after selection, at its exact size;
  candidate generation, filtering and selection semantics are unchanged.
- Ground LOD regions share one immutable source capture. Stream input budgets are checked
  during capture and before C ABI triangle conversion; rejected captures preserve live regions.
  These limits do not bound total Engine memory, build scratch, or host-owned input buffers.
- Native movement headers and implementations now live under `motion/`, with a separate compiled
  `bts_motion` boundary. C++ include paths change without forwarding headers; C ABI layouts and
  Java behavior are unchanged. Avoidance remains an optional backend under `motion/avoidance`.
- Ground motion coalesces consecutive same-provider snapshots when their surface union is
  certified. Storage seams no longer impose arrival braking or an empty movement frame in
  those plans. Coplanar overlapping tile borders retain true outer clearance; physical actions
  remain explicit. Failed or over-budget union fits preserve the original local plans.
- `NavigationEngineSettings.maximumCachedPathBytes` (and its C/Java equivalent) now bounds the
  retained path-cache payload of the whole Engine, not each region independently. The default
  remains 8 MiB. Pressure evicts the oldest entry from the least-recently-used region; oversized
  results are still returned without caching. This is not a limit on navmesh, build scratch or
  caller-owned plans, and does not bound process RSS. The ABI layout is unchanged.

### Added

- A shared `BeyondTheStars::CAPI` library with an explicit, versioned export
  surface intended for Java, JavaScript and other foreign-language bindings.
- Immutable-world snapshots, budgeted asynchronous queries, cancellation,
  query diagnostics, continuous trajectories and movement control in C ABI 1.2.
- Versioned function-table discovery through `bts_native_get_api`.
- ABI export baselines plus compatibility tests for an ABI 1.1 C consumer and
  an older ABI-1 plugin.
- A Java 25+ FFM SDK in package/module `fr.vriege.beyondthestar`, covering the
  complete C ABI surface with deterministic handle ownership, Gradle
  packaging, native integration runners and validated reference Javadoc.
- ABI 1.7 ground settings expose a survivable fall distance and generate
  direction-preserving downward off-mesh links independently from jump links.
- ABI 1.8 adds the `NavigationEngine` composition root, generation-safe region and agent handles,
  Ground/Surface/Volume registration, configured route requests, movement frames and ground
  diagnostic snapshots/statistics.
- ABI 1.9 classifies the exact ground path-extraction failure in the existing debug snapshot layout.
- Ground traversal discovery now searches diagonal and gap crossings, validates swept agent
  clearance, and rejects links whose final navmesh projection exceeds the traversal envelope.
- Exact ABI 1.7 layout-prefix and current dispatch-signature regression tests.
- A high-level Java `navigation.engine` package and stable built-in navigation-domain identifiers.
- ABI 1.12 exposes explicit cross-region connections, including unconstrained, ballistic and
  guided motion envelopes. Java adds zero-configuration `engine.geometry()` ingestion and an
  advanced `engine.links()` builder while compatible adjacent regions remain automatic.
- ABI 1.13 adds persistent Ground streaming, dirty-tile synchronization and publication telemetry.
- ABI 1.14 moves generic route-progress/stall classification into the native movement controller
  and exposes its configurable policy and snapshots through C and Java.
- Ground build reports now separate geometry, rasterization, regions, contours, polygon mesh,
  detail mesh, traversal links and native publication time.

### Changed

- Minecraft retains a configurable access-ordered set of native Ground regions instead of
  replacing the only region whenever the captured build identity changes.

- The C foreign-function implementation is split into core, runtime, motion
  and dispatch modules; C++ internals remain hidden from the shared library.
- Product version and C ABI version are now reported separately.
- The shared-library version is derived from `native_api.h`, making the ABI header the single
  version source for CMake and foreign bindings.
- Minecraft ground planning now uses `NavigationEngine` rather than assembling a provider directly.
- Minecraft failure reports preserve native extraction causes instead of collapsing provider
  failures into a generic disconnected-domain message.
- MinGW artifacts embed their compiler runtime uniformly, so CLion, CTest, Minecraft and Java can
  launch them without a compiler-specific `PATH` or `libwinpthread-1.dll` popup.
- Native architecture checks cover registries, observability, Ground and avoidance in addition to
  the core layer chain.
- Installed third-party notices are selected from the modules actually linked into a package;
  notices remain mandatory until their last covered source has been replaced.
