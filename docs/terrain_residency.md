# Terrain residency policy

Volume streaming and the Surface runtime share `NavigationResidencySettings` and
`NavigationResidencyHint`. Defaults preserve invoker radii and unload hysteresis.
The policy changes admission and retention; it does not change pathfinding costs.

```cpp
stream.configureResidency(NavigationResidencySettings{}
    .prediction(2).retention(4).rebuildWeight(0.1F).eviction());
stream.setInvokerVelocity(invoker, velocity);
stream.setResidencyHint(chunk, NavigationResidencyHint{}.pin().rebuildCost(12));
stream.update();
```

Java uses the same policy for `NavigationStreaming` and `SurfaceStreaming`:

```java
stream.residency(s -> s.predictionSeconds(2).retentionDistance(4)
    .rebuildCostWeight(0.1F).evictUnderPressure(true));
stream.invokerVelocity(invoker, velocity);
stream.residencyHint(terrain, h -> h.pinned(true).rebuildCostMs(12));
stream.update();
```

The setters take effect on the next update. Updating an invoker supplies its full
state; the historical C/Java `updateInvoker` resets velocity to zero. Set velocity
after that call when prediction is wanted. Values use world units and seconds;
the rebuild weight converts the host's millisecond estimate into a distance bias.

Admission ranks pinned terrain first, current demand before predicted demand,
then distance and stable ID. Prediction uses a conservative box swept from the
current position to `position + velocity * predictionSeconds`; intermediate
terrain is covered. Diagonal motion can prefetch terrain outside the exact swept
capsule. Count and estimated-byte limits still apply. A zero prediction horizon
disables prefetching.

Resident priority subtracts `retentionDistance + rebuildCostMs * rebuildCostWeight`.
This discourages exchanges for small distance improvements or costly reloads.
When eviction is enabled and a requested terrain does not fit, lower-priority,
unpinned residents are selected from worst to best. If they cannot free enough
capacity, the loader is not called. Failed replacement loads keep those residents;
Both runtimes stage residency bookkeeping before committing the replacement.
Volume publishes the world atomically; Surface groups provider addition and
victim removal in one planner transaction. Existing captured
providers/snapshots remain owned and usable after eviction.

Pins can retain terrain along a corridor even outside all invoker radii. The host
chooses the IDs using its route/topology mapping and releases pins explicitly with
`pin(false)` / `pinned(false)`. A pin on unloaded terrain requests admission, but
cannot evict another pin or override budgets. Inspect residency counters and
resident IDs/providers to verify that requested terrain was actually admitted.
Unregistration and clear explicitly remove pinned terrain too.

The C ABI 1.69 appends six setters, three per runtime: `residency`,
`residency_hint`, and `invoker_velocity`. Initialize the shared settings/hint
structures with their `BTS_NAVIGATION_RESIDENCY_*_INIT` macros. Invalid structures,
non-finite values and unknown IDs are rejected. Existing structures and table
prefixes are unchanged. C/Java operation guards still reject callback reentry.
The numeric-default audit classifies the hint initializer's two zeros as neutral
metadata: no rebuild-cost bias and no pin. Policy defaults come from the shared
schema; the audit keeps all previous entries and admits this single initializer.

Without pressure, candidate sorting is O(N log N) after O(N I) interest checks
for N registrations and I invokers. Each pressure decision can sort R residents
in O(R log R). Multiple candidates may therefore cost more during sustained
pressure; no general throughput improvement is claimed.

Residency limits sum host estimates. They do not bound transient replacement
allocations, retained old snapshots, allocator overhead or total process memory.
The host supplies rebuild costs; they are not measured or learned automatically.
Automatic corridor-pin leases, editor controls/persistence and applying this
policy to the separate Ground tiled-build cache remain open under PLAN-001.

Validation: shared native residency tests, three external Recast meshes reloaded
after edits, C input-validation contracts and `JavaResidencyTest`. The isolated
`residency-publication` test injects ordinary scalar allocation failures at every
observed point of replacement, checks list/world coherence, then retries.
