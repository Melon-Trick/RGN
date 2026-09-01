# Changelog

All notable product and public-interface changes are recorded here. The
project follows Semantic Versioning for product releases and versions its C ABI
independently as documented in `docs/api_stability.md`.

## 0.2.0 - Unreleased

### Added

- A shared `BeyondTheStars::CAPI` library with an explicit, versioned export
  surface intended for Java, JavaScript and other foreign-language bindings.
- Immutable-world snapshots, budgeted asynchronous queries, cancellation,
  query diagnostics, continuous trajectories and movement control in C ABI 1.2.
- Versioned function-table discovery through `bts_native_get_api`.
- ABI export baselines plus compatibility tests for an ABI 1.1 C consumer and
  an older ABI-1 plugin.
- A Java 22+ FFM SDK in package/module `fr.vriege.beyondthestar`, covering the
  complete C ABI 1.2 surface with deterministic handle ownership, Gradle
  packaging, native integration runners and validated reference Javadoc.
- ABI 1.7 ground settings expose a survivable fall distance and generate
  direction-preserving downward off-mesh links independently from jump links.

### Changed

- The C foreign-function implementation is split into core, runtime, motion
  and dispatch modules; C++ internals remain hidden from the shared library.
- Product version and C ABI version are now reported separately.
