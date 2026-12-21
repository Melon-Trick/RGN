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
