# Optional numeric transport

The initial scan found three identical writers. Searching by the JNI class signature also identified a permit writer, an inline movement writer and three readers. All eight sites now use one pair of functions in JNI support. There is one presence check on read and one factory call on write. The converter preserves empty values separately from zero. It checks pending Java exceptions, releases the class reference locally and leaves numeric validity to the operation consuming the value.

The application still supplies the same values. No additional cache, global class reference, peer, field, callback or public method was introduced. A local helper keeps the lifetime inside the operation. Caching class metadata would need a separate class-loader lifetime contract and evidence of a benefit on actual navigation.

## Functional scope

The following checks passed on Windows x64 Release and Linux x64 Debug with JDK 25 and `-Xcheck:jni`. Each platform ran 25 cases and the existing mission trace comparison. All 18 normalized command and receipt rows matched between C++ and Java on each platform.

| Suite | Cases |
|---|---|
| Steering, permit protection, profile | Composition, contracts, ownership, resources and consumers for each |
| Model owners | Creation, captures, physics, resources and diagnostics |
| Mission Robot | Journey, interruption, following, resources and isolation |

## Measurement protocol

The original library was built at `1540fef6d`. Each iteration runs the steering composition, model owner creation, permit protection composition and profile composition JNI contract entry points in that order. Use the same library for all four calls inside one JVM and discard the success messages. Keep all assertions active. The measurements include test setup and JNI library identity checks. This is a conversion regression workload with no real-time journey or arrival measurement.

The [before](autonomy-optional-before.svg) and [after](autonomy-optional-after.svg) FlameGraphs cover 20 warmup and 240 measured iterations each on Linux Debug. Use JDK 25 with `-Xbatch -XX:TieredStopAtLevel=1 -XX:+PreserveFramePointer` and perf user CPU clock at 399 Hz with frame pointers. Use the pinned FlameGraph scripts, retaining stacks rooted at RGN JNI entry points, normalizing anonymous JIT map names and rendering at minimum width 3.5. Percentages use retained period weight. Inclusive costs overlap.

| Function | Before inclusive | After inclusive | Before self | After self |
|---|---:|---:|---:|---:|
| JNI FindClass | 17.5% | 18.5% | 0.2% | 0.3% |
| JNI GetFieldID | 12.0% | 12.8% | 0.3% | 0.9% |
| JNI GetStaticMethodID | 3.2% | 3.1% | 0.2% | 0.2% |
| SymbolTable lookup_shared | 7.1% | 6.9% | 7.1% | 6.9% |

These are totals across all JNI conversions. The optional helper frames are sparse. The baseline also had inline conversions with no separate frame. Their individual times cannot be compared reliably from this sample. The number of required lookups per value did not change.

## Release control

The first 21 Windows pairs used different absolute paths for the baseline and rebuilt DLLs. That produced a 1.071 median paired time ratio and 17,728 extra Java bytes per iteration. Every entry point resolves the path with `toRealPath()`, even after loading. The paths differed in length and directory depth. This comparison included unrelated work.

Repeat with **one identical absolute path**. Copy the selected DLL to that path before starting each fresh JVM. Alternate order within 21 pairs using OpenJDK 25.0.1 with `-Xbatch -XX:TieredStopAtLevel=1`. Measure 80 iterations after 20 warmups per process. Report nearest-rank p95. Java allocations include the fixtures and exclude native allocations.

| Metric | Before | After |
|---|---:|---:|
| Wall time per batch, median | 1,033.50 ms | 1,032.88 ms |
| Wall time per batch, p95 | 1,078.18 ms | 1,079.67 ms |
| Calling thread CPU per batch, median | 890.63 ms | 890.63 ms |
| Calling thread CPU per batch, p95 | 937.50 ms | 921.88 ms |
| Calling thread Java bytes per iteration, median | 1,548,832 | 1,548,832 |

The corrected median paired ratio was 0.998. The earlier difference did not reproduce. These results support keeping one implementation for consistency. They do not establish a speedup.
