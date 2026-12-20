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
