# PLAN-001 — avoid copying reciprocal pair inputs

Windows ARM64 Release, LLVM MinGW, base `be0c2e29`. Algorithm extraction had
introduced three owned Vector3 copies when constructing each `ReciprocalPair`,
then two more local copies inside ORCA. Vector3 has an out-of-line copy constructor.
The private synchronous strategy contract now borrows its three vectors and ORCA
reads them by const reference. All callers keep those vectors alive for the call;
strategies return an owned plane and may not retain borrowed inputs. No public ABI,
solver equation, physical certificate, threshold or fallback changes.

## Measurements

Eight alternating runs, warmup, bidirectional reference controls, identical
`native-common.json` policy. No build or lint ran during measurement. Durations
below are process elapsed medians used by the existing regression framework;
per-size native timings and checksum are retained in its raw reports.

| Reference | Reference ms | Candidate ms | Result |
| --- | ---: | ---: | --- |
| Immediately before this change | 70.7113 | 62.6695 | Pass, **11.37% reduction** |
| Historical `209a4af3` | 60.7579 | 62.5708 | Pass, unchanged ceiling **66.8337 ms** |

Functional metrics/checksum and reference stability controls pass. This closes
the reproduced avoidance timing regression on this configuration, following the
[empty physical-pair fix](../avoidance-empty-physical-20260929/README.md). Its
former failures remain retained. It is not a guarantee for other hardware and
does not remove the later synchronous forecast latency.

## Validation

- Eight targeted native/ABI/benchmark checks plus Java pass in 14.30 s.
- Ten checks including historical Studio crowd routes and fluidity pass in 53.75 s.
- Existing patrol and flight-swarm suites pass (edited/original, both directions)
  in 21.68 s. No scenario or threshold was relaxed.
- Both modified units pass repository clang-tidy after adding the direct vector
  include identified by the header check. No diagnostic suppression added.

`validation.tar.xz` contains the policies, commands, executable hashes, eight-run
distributions, raw timings, tests and lint logs. `manifest.json` hashes each entry.
The scoped comparison reports use `benchmarks.avoidance.timing.passed`; their
root `passed` remains the framework's default false because this diagnostic script
does not execute the complete native regression campaign.

Reproduce contracts with the existing development runner and the retained
`pair-borrow-policy.json`; reproduce comparisons with the retained script, the
preserved pre-change executable and `build/Windows/reserved-traffic-reference`.
