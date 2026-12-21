# Live metadata across the Java boundary

The [mixed terrain measurements](autonomy-mixed.md) exposed repeated field lookup during planning. This test isolates a change in the C++ binding in `ce8e70ac4` against the binaries from `e289e8141`. The kernel, public Java API, models, world queries and actuator remain unchanged. The six cases are synthetic. They cannot establish how much time Voyager spends in its host.

## Lifetime and failure behavior

A movement world remembers the two field IDs of the metadata record, two of its revision and three of its gravity vector. A Ground sampler remembers two revision IDs. Each group resolves on first use against the actual returned object and publishes only after all lookups for that group succeed. One-off conversions use the same readers with temporary storage.

[JNI field access](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/functions.html#getfieldid) separates resolution from reading. [JNI lifetime rules](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html#accessing-fields-and-methods) require the class to stay alive while IDs are reused. [JLS 12.7](https://docs.oracle.com/javase/specs/jls/se25/html/jls-12.html#jls-12.7) ties unloading to reachability of the defining loader. The existing dispatch retains the typed bridge and callback and checks Java thread ownership before conversion. Its resolved return types are final RGN records. IDs never cross dispatch lifetimes or enter a process-wide table. A future return type with polymorphic layouts would need its own lifetime and type check.

Each poll still calls the host and reads the current values. Retaining a revision or a vector between calls would hide changes. No extra JNI references or per-query heap containers are retained. The space and work per poll remain O(1). The first successful poll pays for name lookup. Subsequent polls use the resolved IDs directly.

Windows x64 control reports give the fixed native costs in bytes. One following world grew from 344 to 400, a pair from 688 to 800 and a Ground sampler from 88 to 104. The provider stayed at 88. These sizes count against existing limits. Hosts using exact previous limits should query the current controls. Source geometry, JVM heap and allocator overhead are separate.

## Paired release measurements

Windows x64, JDK 25 with batch compilation and tier 1, seven process pairs alternating which DLL ran first. Each JVM used the same absolute library path. Timings are milliseconds, median / p95, baseline then changed. No JVMTI agent, perf or checked JNI was active during timing. The clock includes host callbacks and dispatch. Java thread allocation counters exclude native storage and thread CPU times have coarse resolution.

### Mixed terrain

Each process ran 21 automatic trips per case and discarded the first six. That leaves 105 measurements per case and build, 1,260 measured trips total. IDs follow the [mixed terrain cases](autonomy-mixed.md#reasoning-and-controls). The command clock stops at the first returned effect, motion at the first observation with positive simulated elapsed time. The four refusals never issue a command.

| Case | First command before | After | First motion before | After | End before | After |
|---|---:|---:|---:|---:|---:|---:|
| 1 | 46.830 / 49.479 | 21.610 / 24.458 | 46.908 / 49.566 | 21.681 / 24.524 | 51.706 / 54.278 | 25.583 / 30.196 |
| 2 | 16.941 / 18.016 | 7.848 / 8.725 | 17.016 / 18.095 | 7.909 / 8.786 | 19.910 / 21.215 | 10.219 / 11.135 |
| 3 | — | — | — | — | 37.255 / 38.644 | 16.890 / 18.363 |
| 4 | — | — | — | — | 4.548 / 5.024 | 2.274 / 2.605 |
| 5 | — | — | — | — | 39.638 / 50.656 | 17.535 / 18.415 |
| 6 | — | — | — | — | 37.132 / 49.442 | 16.283 / 17.278 |

| Case | Mean thread CPU before / after | Median Java bytes | Work | Resident source bytes | Landing checks | Effects |
|---|---:|---:|---:|---:|---:|---:|
| 1 | 52.530 / 25.149 | 2,016,352 | 18,321 | 3,256 | 5 | 69 |
| 2 | 19.792 / 10.268 | 793,592 | 8,055 | 3,368 | 5 | 43 |
| 3 | 37.202 / 16.964 | 1,434,560 | 14,497 | 3,256 | 1 | 0 |
| 4 | 4.762 / 2.530 | 172,296 | 2,616 | 3,368 | 1 | 0 |
| 5 | 41.369 / 17.560 | 1,487,760 | 15,120 | 3,160 | 0 | 0 |
| 6 | 38.095 / 16.369 | 1,375,064 | 14,915 | 3,272 | 0 | 0 |

Single entries matched across builds. The p95 allocation matched the median except for case 2 at 793,656 bytes in both builds. Median end time fell in all 42 case pairs, by 47.1% to 57.3%. The median time to the first command fell by 53.9% from the platform and 53.7% from the air. Even after this change the platform case takes more than 20 ms at the median. No frame deadline is implied.

### Independent regional check

Three windows per trip, ten warmups then 30 measured trips per domain in each process, 210 per cell. The p95 varies substantially on these shorter runs.

| Domain | Command before | After | Motion before | After | End before | After |
|---|---:|---:|---:|---:|---:|---:|
| Declared | 1.585 / 3.904 | 1.103 / 3.254 | 1.686 / 4.009 | 1.184 / 3.337 | 9.249 / 12.532 | 7.227 / 10.328 |
| Ground | 4.535 / 7.363 | 3.208 / 6.172 | 4.639 / 7.464 | 3.295 / 6.257 | 11.363 / 17.405 | 8.582 / 14.202 |
| Volume | 1.600 / 2.330 | 1.141 / 1.688 | 1.700 / 2.432 | 1.224 / 1.851 | 6.885 / 7.902 | 5.407 / 6.148 |

| Domain | Mean thread CPU before / after | Java bytes median and p95 | Validations | Effects | Regional peak bytes |
|---|---:|---:|---:|---:|---:|
| Declared | 8.482 / 7.589 | 255,856 | 29 | 81 | 2,368 |
| Ground | 11.458 / 8.929 | 262,240 | 104 | 54 | 3,552 |
| Volume | 7.366 / 4.985 | 182,008 | 23 | 54 | 480 |

Single entries matched across builds. Regional peak counts retained regional data. The fixed binding controls above are accounted separately. Neither fixture measures whole-process peak RSS.

## Lookup counts and sampling

On Linux x64 Debug under WSL, a temporary [JVMTI function table interceptor](https://docs.oracle.com/en/java/javase/25/docs/specs/jvmti.html#SetJNIFunctionTable) counted calls to `GetFieldID` with RGN declaring classes in separate JVMs. The same six automatic cases ran once and twice per case. Subtracting the totals removes the common startup work. The counter measures symbolic field resolutions, not object reads or total calls into the host.

| Scope | Before | After |
|---|---:|---:|
| One pass including setup | 787,037 | 20,929 |
| Two passes including setup | 1,572,507 | 40,291 |
| Incremental six trips | 785,470 | 19,362 |
| Each revision component, one pass | 168,267 | 2,328 |
| Each vector component, one pass | 88,102 | 1,256 |
| Each movement check field, one pass | 1,574 | 1,574 |

The [before](autonomy-metadata-before.svg) and [after](autonomy-metadata-after.svg) FlameGraphs use perf user CPU at 399 Hz with frame pointers, JDK 25 batch tier 1 and preserved JVM frame pointers. Each ran 26 trips per case without the counter. There were 2,582 and 1,604 raw samples. The graphs start at the first RGN JNI frame. Percentages are inclusive / leaf shares of retained period weight. Families overlap, and a larger share can reflect a smaller denominator.

| Stack family | Before | After |
|---|---:|---:|
| Advance | 94.9 / 0 | 92.3 / 0 |
| Search step | 91.1 / 0 | 87.3 / .1 |
| Preparation | 29.7 / .3 | 35.5 / 0 |
| Capture | 2.4 / .2 | 3.0 / .3 |
| World metadata inspection | 47.8 / 1.4 | 33.1 / 3.0 |
| World revision | 47.4 / .1 | 32.8 / 0 |
| World validation | 13.1 / .2 | 19.9 / .1 |
| GetFieldID | 29.0 / 4.1 | 2.1 / .3 |
| GetObjectClass | 2.5 / 1.6 | .1 / .1 |
| FindClass | 3.2 / .1 | 5.8 / .3 |
| GetMethodID | 1.8 / .1 | 3.1 / .1 |

Before the change, 21.4 percentage points of field lookup came through movement world inspection and 5.8 through Ground sampler revision. Host callbacks and live checks still consume CPU. Geometry and topology are prepared before the steady-state queries, smoothing is disabled and admission falls below sampling resolution. The profile does not separate every Java allocation or host operation.

## Regression checks

The new owner tests also passed against the old Windows DLL. They observe changed gravity through the host model, isolate two warmed owners, distinguish a revision changed only in the identity sign bit and preserve the original exception from a later metadata poll. The existing Ground test checks revision invalidation while planning.

On Windows x64 Release and Linux x64 Debug, 37 checked JNI categories passed per platform across model owners, Ground, sessions, movement sources, composition, public contexts and preparations, streaming and mixed journeys. Both libraries retained 497 declared exports. The paired C++ and Java checks matched 112 mixed effects, 2,520 planar decisions, 12 calibration results, 357 drone effects, 938 shared-map effects, 54 regional effects, 326 streaming rows, 18 standard rows and five replay files per platform.
