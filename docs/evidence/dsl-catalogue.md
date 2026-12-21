# Catalogue conversion before DSL migration

The original mixed Java client failed while importing four movements under a 2,048-byte conversion limit. The binding held each complete definition twice. It now reserves stable key and duration storage and constructs the final input descriptors directly. Conversion takes O(R + K + D) time and temporary space for R rows, K encoded key bytes and D durations. This removes one O(R) copy pass. All views expire after the native builder consumes them.

The original conversion peaked at 2,084 bytes when allowed 2,100 bytes. The new conversion peaked at 1,252 bytes under the original 2,048-byte limit, saving 832 bytes (39.9%). The two successful runs used 280 work units for the profile and 270,127 for planning. No limit changed. The unmodified mixed contract and the three five-category catalogue suites passed on Windows and Linux with JNI checks enabled. Ground, GroundSession and Volume also passed on Windows.

## Independent setup benchmark

Windows x64 Release on Ryzen 7 7735HS, JDK 25 with batch compilation and tier 1. Five paired JVM launches in alternating order per configuration, 2,200 iterations each with 200 discarded. Each sample covers a single-entry catalogue with two durations, lookup and release. Values are pooled over 10,000 observations per row.

| Lifetime | Build | Median µs | p95 µs | p99 µs | Variance µs² | Mean thread CPU µs |
|---|---|---:|---:|---:|---:|---:|
| Explicit | Before | 45.4 | 76.7 | 121.7 | 43,399 | 51.6 |
| Explicit | After | 45.2 | 71.9 | 144.4 | 45,996 | 56.3 |
| Automatic | Before | 47.9 | 108.4 | 217.3 | 54,733 | 56.3 |
| Automatic | After | 47.4 | 99.0 | 253.1 | 60,848 | 62.5 |

The median Java thread allocation was 1,664 bytes. All rows recorded 20 work units, 784 peak and 760 resident native catalogue bytes. These counters exclude conversion scratch. Both p99 and the coarse CPU estimate rose. This run supports a memory reduction on the mixed input. It cannot establish a latency improvement or predict journey throughput.

## Native sampling

Linux x64 Debug under WSL, JDK 25 tier 1 with frame pointers, 16,000 explicit catalogue builds per run. Linux perf sampled user CPU at 399 Hz with frame pointers. The [before](dsl-catalogue-before.svg) and [after](dsl-catalogue-after.svg) graphs start at the first RGN JNI frame. There were 632 and 684 samples respectively. The inclusive share of catalogue capture changed from 49.7% to 48.3%, input conversion from 32.7% to 31.0% and native construction from 23.5% to 24.4%. Nested samples overlap. Sampling noise and the Debug configuration preclude a speed claim.
