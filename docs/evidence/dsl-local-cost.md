# Local journey cost

## Method

One agent starts on a platform and traverses two domains. The scene has platforms at x 0–6 and 10–16, z 0–8 and a barrier between them up to y 2. The physical step is 0.125 model time units. The prebuilt world, pilot and profile exist before each timer. Each sample opens one journey, submits to the synchronous driver and runs to settlement. The first command includes delivery of the first receipt. First motion is the first observed increase in physical time. The end timestamp precedes inspection, output and destruction.

Use the same arguments as for the local conformance runner with `dsl/conformance/measure.py` instead. The two clients alternate process order for five pairs per language. Each process runs 26 trips. The first-run column is the median of five first trips in fresh processes after world setup. The first six trips per process are excluded from the other columns. Each warm cell pools 100 observations. Times are milliseconds. Triplets are median / p95 / p99. Variance is population variance of completion time in ms². The p99 estimate is sensitive to individual outliers.

Windows x64 Release on Ryzen 7 7735HS, MinGW GCC 13.1 with -O3, JDK 25 with batch compilation and tier 1, JNI checks disabled for timing. The Java pilot allocates host callback objects and communicates through JNI. The C++ pilot runs in process without those crossings. Comparing the façade with its own direct API isolates the change more closely than comparing the two languages.

## Before owner-access checks

| Client | First run | First command | First motion | Completion | Variance |
|---|---:|---|---|---|---:|
| C++ direct | 2.796 | 2.544 / 4.670 / 5.812 | 2.550 / 4.675 / 5.817 | 2.790 / 4.858 / 6.194 | 0.849 |
| C++ DSL | 3.653 | 2.401 / 4.346 / 5.281 | 2.406 / 4.350 / 5.287 | 2.642 / 4.532 / 5.503 | 0.576 |
| Java direct | 238.480 | 45.932 / 65.516 / 72.430 | 46.128 / 65.744 / 72.595 | 54.822 / 79.164 / 83.949 | 101.441 |
| Java DSL | 289.596 | 50.644 / 61.217 / 67.147 | 50.793 / 61.378 / 67.336 | 60.957 / 72.639 / 80.478 | 54.279 |

Both C++ paths used 461 tracked allocations and a 17,137-byte tracked peak. Java median thread allocations were 2,016,168 and 2,020,056 bytes respectively. Mean thread CPU was 54.53 and 57.03 ms. These are different accounting domains. Java thread bytes exclude native allocations. Neither figure is whole-process memory. Planning work was 17,912 credits for both C++ clients and 18,321 for both Java clients, which include host boundary charges. Each run recorded 3,256 resident source bytes, five landing checks and 69 effects.

## Linux sampling

The [native profile](dsl-local-before.svg) and [Java JNI profile](dsl-local-java-before.svg) use WSL, the Debug kernel, user CPU at 399 Hz and frame pointers. The C++ façade and test were compiled with -O2 and frame pointers, the JVM used tier 1 and preserved frame pointers. FlameGraph stacks begin at the first C++ DSL or RGN JNI frame. The sampled runs are independent of Windows timing.

The native run had 667 raw samples across 140 DSL journeys. The Java run had 1,087 across 26. The planning poll accounted for 91.44% and 80.9% of retained period weight respectively. The native DSL tick was inclusive of 98.8% with no observed leaf weight. Inclusive shares overlap and cannot be added. These measurements do not isolate GC pauses, native callback costs or transferred bytes. A sampling profile cannot establish an exclusive overhead of zero.

## After owner-access checks

The same commands, inputs, builds and sample counts produced the following results.

| Client | First run | First command | First motion | Completion | Variance |
|---|---:|---|---|---|---:|
| C++ direct | 2.050 | 1.556 / 2.125 / 2.314 | 1.558 / 2.128 / 2.317 | 1.700 / 2.274 / 2.485 | 0.114 |
| C++ DSL | 1.819 | 1.479 / 2.086 / 2.428 | 1.482 / 2.090 / 2.431 | 1.623 / 2.335 / 2.542 | 0.097 |
| Java direct | 264.562 | 41.486 / 55.303 / 64.209 | 41.643 / 55.568 / 64.525 | 49.689 / 65.065 / 78.353 | 56.125 |
| Java DSL | 225.171 | 44.042 / 67.153 / 71.298 | 44.142 / 67.369 / 72.423 | 52.609 / 80.504 / 85.901 | 159.438 |

The [native profile after the change](dsl-local-after.svg) had 669 raw samples. The planning poll held 93.09% of retained weight and the DSL tick had no observed leaf weight. The [Java JNI profile after the change](dsl-local-java-after.svg) had 975 samples. The planning poll held 81.9%. No new native operation was added to the tick.

Native tracked allocations and peak, Java median thread allocations, planning work, source residence and effect counts were unchanged. Java direct and DSL mean thread CPU were 47.34 and 50.63 ms. The Java DSL still allocated 3,888 more bytes per trip than the direct binding. It had a higher p99 in the second trial, both against the direct client and against its own baseline. Variation in direct runs was substantial, particularly in C++. These runs cannot establish a speedup or attribute the tail to the access guard. The next performance investigation should separate frame creation and application callbacks from JNI marshalling.
