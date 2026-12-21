# Profile construction and adaptive following

## Preserving look-ahead

A captured following section lost its optional adaptive settings when copying scalar fields into owned storage. A direct regression failed on Windows and Linux before the fix. Common, profile and permitted request captures now retain all three values (minimum distance 0.25, horizon 0.6, lateral acceleration 8). All 27 navigation profile tests passed on Windows x64 Release and Linux x64 Debug under WSL. The copy is constant in time and space. The regular validator also sees the captured values again.

The control builds six explicit configurations per round with a shared set of inputs. It captures a fresh common layer and a profile layer per build, resolves the immutable snapshot, inspects selected values and retires it. Reproduce with `rgn.navigation-profile-contracts explicit 24000`. The checksum only covers the six varying sections. A separate assertion checks adaptive following, which intentionally differed before the fix.

| Windows Release, ns per profile | Median | p95 |
| --- | ---: | ---: |
| Original capture | 4,405 | 6,051 |
| Corrected capture | 4,226 | 6,937 |

One warm-up pair and 13 alternating pairs of processes, 4,000 rounds each. Percentiles use the process means. Median paired difference +41 ns, within run variability. Both runs used 62 tracked allocations and 784 credits per six builds, 8,662 bytes maximum live and peak PMR payload during setup and zero after retirement. These counters exclude standard string storage. This measures construction alone. No command, movement or arrival occurs in this benchmark.

Linux Debug CPU-clock sampling at 399 Hz with frame pointers over 144,000 builds yielded 2,266 [before](autonomy-profiles-explicit.svg) and 1,993 [after](autonomy-profiles-capture.svg) samples. Inclusive / self shares under the harness were 50.2 / 0.4% then 51.7 / 0.7% in profile build, 24.6 / 0.7% then 25.0 / 0.4% in capture. Each ran once per build. No speedup is claimed.

## Six native presets

The common configuration uses A*, adaptive following, a greedy shortcut and 128 smoothing trials. The explicit witness captures an additional profile layer. The compact witness expands one typed preset during construction. Each run builds new snapshots from the same common settings, with the same permissions and revisions. The profile builder owns the fixed selection. The published configuration contains ordinary sections. Additional chain copying for Responsive costs O(P + K) work and temporary storage for P passes and K key bytes. Other presets need constant additional work and storage. Duplicate and overlapping declarations fail, as do missing prerequisites, increased caps, and tolerances outside the supplied measurement range.

Windows x64 Release used one warm-up pair and 13 alternating process pairs, each running 4,000 rounds of six profiles. Median / p95 of process means was 3,605 / 4,259 ns per explicit profile and 3,209 / 3,778 ns per preset. Median paired difference was −396 ns. The explicit and compact forms respectively used 784 and 665 credits per six builds, 62 and 60 PMR allocations, 8,662 and 8,631 peak tracked bytes, and 1,936 live bytes each after builder retirement. Each returned to zero after releasing the snapshot. The explicit layer includes its own variable keys. Both forms resolve once per profile. No policy dispatch runs during search or execution.

Linux x64 Debug on WSL used the same six builds over 24,000 rounds at 399 Hz. Compare the [explicit form](autonomy-profiles-longhand.svg) (1,920 samples) with the [preset](autonomy-profiles-preset.svg) (1,619). Inclusive / self CPU shares under the harness were 23.8 / 0.4% and 22.1 / 0.4% in capture, 52.5 / 0.4% and 56.5 / 0.9% in profile build. Relative shares change when the extra capture layer disappears. Use `explicit` and `preset` followed by the round count.

### Shared Ground and simulated execution

Six profiles shared one mesh, fixed actions and identical endpoints. On the direct leg the default business objective chose 1.5 s at cost 0.75. Fastest chose a different prepared action taking 1 s. The search peak increased from 7,176 to 10,632 bytes. Retained sequence storage stayed at 296 bytes. Halving all four caps still fit the original solution with unchanged usage. Zero path capacity produced a memory refusal and no prepared sequence. There was no retry.

The separate `trips 43` benchmark paired each preset with its explicit equivalent on three routes, alternating their order. The 8 Hz Studio force simulator integrates the commands and returns receipts. All 1,548 executions arrived and released authority, including warm-up. For every pair, command kinds, observed velocity samples, trial counts and stage credits matched. The first three pairs per mode and route were discarded for timing, leaving 240 observations per row. Total child process CPU including warm-up was 6.34 s. Times in microseconds start after profile construction and fixture setup, before building the plan. Planning includes source construction, search and physical preparation. The host clock includes observation, proposal, submission and acknowledgement. These are native tests without JNI or a live game.

| Route and form | Planning median | Smoothing median | Admission median | First command median / p95 | First movement median / p95 | Release median / p95 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Direct explicit | 323 | 7.8 | 2.7 | 343 / 590 | 349 / 600 | 368 / 625 |
| Direct preset | 338 | 8.0 | 2.6 | 353 / 596 | 358 / 604 | 375 / 622 |
| Platform explicit | 8,658 | 70.2 | 8.0 | 8,766 / 13,236 | 8,779 / 13,252 | 8,984 / 13,470 |
| Platform preset | 8,389 | 71.5 | 8.0 | 8,474 / 12,865 | 8,484 / 12,879 | 8,647 / 13,122 |
| Shortcut explicit | 2,197 | 17.0 | 5.2 | 2,279 / 4,034 | 2,288 / 4,054 | 2,390 / 4,265 |
| Shortcut preset | 2,188 | 16.7 | 5.0 | 2,264 / 3,851 | 2,275 / 3,864 | 2,379 / 4,026 |

Across modes, the direct, platform and shortcut routes used 80–94, 551–596 and 83–273 tracked allocations respectively. Peak bytes were 12,536–15,992, 13,992–16,296 and 12,552–16,072. Live bytes at release were 1,256, 1,856–2,152 and 1,256–1,552. Allocator metadata and untracked host storage are excluded. Variation in first-command times exceeds the setup difference. These trials establish parity, with no demonstrated speedup during a trip.

On the shortcut route Balanced consumed 14,077 planning credits, 85 smoothing, 29 admission, 1,041 execution and 686 host. Responsive with zero trials skipped one unsuccessful shortcut and used 82 smoothing credits. Natural used 132 and preserved the fixed first junction on the platform route. Its total observed velocity variation, measured as the sum of successive velocity difference lengths, matched Balanced on all three routes (3.00, 37.33, 12.05). No comfort improvement was observed. Fastest used 9, 31 and 9 commands versus 13, 52 and 26, with variations 4.50, 40.56 and 8.40. Shorter duration can come with more abrupt changes.

## Why expand at construction

A second planning pipeline per preset would duplicate admission checks and hide the effective values. Expansion through the existing typed resolver preserves provenance, explicit request rights and physical validation. Per-host inputs avoid imposing game units or machine-specific defaults. The tradeoffs reflect [OMPL's distinction between the search and its objective](https://ompl.kavrakilab.org/optimalPlanning.html), [Nav2 goal tolerances](https://docs.nav2.org/rolling/configuration_and_development/configuration_guide/core_servers/controller_server/controller_server_plugins/simple_goal_checker/), [velocity-dependent look-ahead](https://docs.nav2.org/rolling/configuration_and_development/configuration_guide/controller_plugins/configuring_regulated_pp/) and [resource tuning](https://docs.nav2.org/rolling/configuration_and_development/tuning_guide/).

The final native target ran 30 profile categories per platform, including three dedicated to preset refusals, shared Ground and observed execution. Windows used x64 Release and Linux used x64 Debug on WSL.

## Java profile parity

The Java builder supplies typed data to the C++ resolver. JNI revision 134 adds an optional value to the internal setup record. A bounded public read exposes the effective planning sections changed by presets. A zero-credit inspection returns a work refusal without a partial value. No extra JNI entry point is required.

The six explicit and preset pairs returned equal tuning records. Two legal movements on a 1.5-unit segment produced the same duration choices as C++ (1.5 seconds for five modes, 1 second for Fastest). Both JVM forms sampled physical trajectories. This compares choices on equivalent direct legs. The Java mesh, incoming host state, movement descriptions and host validator differ from the native Studio fixture. Java did not repeat the three native actuator trials.

### Setup cost through JNI

Each sample builds, resolves, inspects and closes one profile with a single selected movement. The explicit witness sets LowMemory caps on the common layer because the Java profile section builder does not expose every byte pool. Native preset expansion applies the caps on the profile layer. Values are equivalent, origins can differ. This is setup with a diagnostic read, outside the per-command loop.

Windows x64 Release and JDK 25 used nine alternating process pairs, 1,500 profiles per process, 300 discarded for warm-up. Across 10,800 samples per form, explicit median / p95 was 361.65 / 648.10 µs and preset median / p95 was 338.80 / 560.80 µs. Mean thread CPU was 386.28 and 360.24 µs. Median allocated JVM thread bytes were 10,464 and 10,224. Median paired difference was −19.20 µs, with two pairs in the opposite direction. Setup work was 2,108 versus 2,033 credits per six profiles. Native capture peaked at 5,662 versus 5,591 bytes. Both reported 535 conversion peak bytes, 1,056 staging peak bytes and 128 resident following table bytes. These separate phase counters do not sum to process memory.

Linux x64 Debug on WSL used 18,000 builds per recording under JDK 25 with frame pointers, synchronous compilation at tier 1 and 399 Hz CPU-clock sampling. The [original explicit benchmark](autonomy-profiles-java-explicit.svg) preceded the Java API change and used the pre-fix capture library. Its varying-section checksum excludes adaptive settings. The [same-binary explicit witness](autonomy-profiles-java-longhand.svg) and [preset](autonomy-profiles-java-preset.svg) both use corrected capture. All checksums were 17,303,763,000. Sample counts were 10,504, 3,734 and 3,912 respectively. The original recording overlapped native compilation. Compare CPU distribution only.

| Inclusive / self share under JNI | Original | Explicit | Preset |
| --- | ---: | ---: | ---: |
| Catalogue profile entry | 70.5 / 0.0% | 71.7 / 0.0% | 72.0 / 0.0% |
| Diagnostic read entry | 22.6 / 0.0% | 22.6 / 0.0% | 21.7 / 0.0% |
| GetFieldID wrapper | 16.1 / 0.2% | 15.1 / 0.1% | 15.7 / 0.4% |
| FindClass wrapper | 15.8 / 0.1% | 14.7 / 0.2% | 13.7 / 0.3% |

Each build uses one creation and one inspection entry. The self share for shared symbol lookup was 8.9%, 6.7% and 7.2%. Inclusive costs overlap. These measurements do not identify the bottleneck in a host's movement validation loop.

All 30 targeted JNI categories passed with checked JNI on each platform. The tests cover public and internal profiles, builder composition, algorithms, smoothing, ownership and quotas. The smoothing contract now compares all ten selections with the registered native keys. Both binaries matched all 488 declared exports.
