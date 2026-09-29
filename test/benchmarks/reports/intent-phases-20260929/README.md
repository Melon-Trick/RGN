# ARCH-001 — separate physical intention admission phases

Base `f8767207`, Windows ARM64 Release. The previous 200-line `step` combined
source validation, live/cache selection, forecasting, publication and exception
fallback. `IntentStep` is now a stack-owned synchronous transaction borrowing the
existing `IntentRuntime`, source spans, settings and cache slots. It adds no heap
allocation, backend, global state or public ABI.

Active-cache reuse, paced-refusal reuse, the recovery decision, ordinary publication,
recovery preparation and recovery publication have named operations. They share
the existing validation and publication certificate. Replacing a staged candidate
still invalidates its old reactive certificate before any callback or exception;
the previous NOLINT for a local dead-store false positive is no longer needed.

Clang's cognitive-complexity measurement gives **92** for the old `step`, **20**
for the new `run`, and **2–21** for the extracted methods. This is a measured
local reduction, not a new threshold or a global architecture certification.

Validation:

- Eight native/ABI/ownership contracts and Java pass, including existing deferred
  preparation, cancellation, stale snapshots, allocation refusals and exceptions
  after overwriting a reactive candidate: 26.34 s including build/Java.
- Final ten-test checkpoint includes both historical patrol/swarm suites, with
  original/edited worlds and both directions: 25.31 s.
- The eight Studio reports have identical selected native payload hashes before
  and after: all agent data (including routes, corridors, curves, applied trails,
  dynamics and strict limits), intention decisions/work/retained bytes, simulation
  time and steps. Only `agents[*].query_ms` is excluded within that payload;
  top-level build/render timing metadata is outside it.
- Four modified/new units pass repository clang-tidy. No warnings disabled.

`validation.tar.xz` preserves tests, policies, complexity logs and selected native
baseline payloads. `equivalence.json` records matching before/after hashes and the
excluded field. `manifest.json` identifies archive entries.

This separates the transaction for the next begin/finish implementation. **Cold
forecasts during a simulation are still synchronous.** No ABI 1.120 or pending
Studio frame is delivered by this refactor; those remain PLAN-001 obligations.
