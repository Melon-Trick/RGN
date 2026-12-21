# Duplication review after the Autonomy changes

## Coverage and decisions

Revision `d4d4246c4` was compared with `7c99ded39`. The [original scan](autonomy-baseline.md#initial-duplication-review) covered 1,353 maintained files. The same filters now include 1,424. An additional pass included the 13 build and binding templates, five interface definition files and the workflow, for 1,443 files. These 19 files introduced no additional ten-line matches. Generated files, third-party and reference material, imported integration code, fixture data, archived reports and wrapper files stay outside this review.

For each Git tree, compare windows of ten trimmed lines. Skip empty lines, braces alone, closing braces with a semicolon, lines beginning with comment markers, asterisks or preprocessor directives, and package, import and using statements. Ignore overlapping windows in a single file. Merge adjacent matching windows at a constant offset. The initial result reproduced the counts in the original review. One repeated block can contribute several pairs.

| Area | Original | Before the native pilot consolidation | Final |
|---|---:|---:|---:|
| Kernel | 14 | 12 | 12 |
| JNI C++ | 17 | 16 | 16 |
| Java | 7 | 8 | 8 |
| C bindings | 0 | 0 | 0 |
| Kernel and Studio overlap | 1 | 1 | 1 |
| Tooling | 1 | 1 | 1 |
| Tests | 203 | 204 | 202 |
| Total | 243 | 242 | 240 |

Five non-test pairs were new relative to the baseline. Four come from the JNI signatures and arguments shared by opening and replaying a journey. Both call the same creation function. Opening publishes an owner, while replay must isolate it and omit the target. The fifth is the plan and session frame wrapper. The methods have the same spelling but resolve to different JNI entry points, handle types and reports. Both already use the native frame scheduler. The [earlier ownership review](autonomy-ownership.md) explains why these distinctions matter.

### Short methods and limitations

A separate pass compared exact token sequences inside function, method and constructor bodies, ignoring comments and whitespace. It retained names, operators and constants. It used temporary Tree-sitter 0.27.0 with C++ 0.23.4, Java 0.23.5 and C 0.24.2. Headers used the C++ grammar. JNI calling convention macros were removed from C++ input. No parser dependency ships with RGN.

The final pass examined 1,346 C, C++ and Java files and extracted 8,302 C++ bodies, 6,410 Java bodies and nine C bodies. At 20 tokens or more the baseline had 112 repeated groups. Before consolidating the two native rules there were 117. The final 115 consist of 57 groups outside tests, 51 confined to tests and seven crossing that boundary. Of these, 40 meet a 35-token threshold. These groups count distinct token sequences, whereas the first table counts pairs. The parser reported diagnostics in 127 files, including default arguments and macros. Sixteen recognized C++ bodies with parse errors were excluded. The line scan still includes those files. Malformed parse trees can hide other declarations. Neither scan detects every renamed or reordered decision.

Python 3.12 also parsed the 51 maintained Python files. Of 251 function definitions, comparing bodies with at least 20 syntax nodes found the same two repeated groups as the baseline. Two projection commands parse common arguments and dispatch to different renderers. Two generator tests implement the same refusal assertion.

| Finding | Disposition |
|---|---|
| Action completion and journey settlement | Both had independent lists of terminal phases. One internal predicate now controls publication, retirement and journey settlement. Stopping still awaits the final receipt. |
| Trace writer | A single byte transfer now writes both the release flag and other one-byte codes. The reader retains its input validation. |
| Fixture methods introduced during Autonomy | The remaining new groups are two submit delegates, three world metadata implementations and two observation methods. They use separately owned hosts. The worlds currently declare equal gravity but can vary it independently. |
| Existing JNI instance checks | Three helpers in avoidance, steering fields and group proofs repeat class lookup, type checking and local reference cleanup. This remains a candidate for a common JNI utility. Preserve class-loader scope and exception behavior. |
| Existing Studio force simulation | The stop window and permit validator both add the switch offset to observation time. A future change to timestamp units must cover both consumers. |
| Other method matches | Examples include scoped peer entry, grant checks, error translation, vector formulas in independent test oracles and phase forwarding. A shared spelling alone does not establish interchangeable behavior. |

Thirty native tests and nine checked JNI categories passed on each platform after consolidation. The old Windows JNI library also read the five new flight files. The current native and Java readers accepted 14,344, 14,550, 2,091, 2,091 and 3,868 bytes for nominal flight, lost response, stale world, refusal and takeover respectively. Both platforms matched the three SDK effect tables and 18 standard journey commands and receipts.

## One comparison loop for three SDK cases

The [mixed terrain](autonomy-mixed.md) harness and the [single-source](autonomy-discrete.md) harness duplicated the journey setup, receipt comparison, terminal checks and timing report. The Java comparison moved into the existing pilot in `d29dda8d6`. The native harness followed in `597355101`. Each host still owns its topology, actuator, expected physical states, refusals and effect export. The common checks exercise automatic dispatch, explicit delivery, automatic recording and offline replay with separate owners. They now compare live and planning checks independently so offsetting errors cannot cancel. An identical grant schedule must also reproduce the same bytes across both native recording modes.

Windows x64 Release and Linux x64 Debug each passed 34 relevant C++ tests. The checked Java comparisons agreed on all 112 mixed, 136 discrete and 99 differential effects per platform. The previous Windows mixed executable and the updated one emitted byte-identical effect tables. The five native test files shrank by 40 physical lines net. This is test maintenance. It does not measure application orchestration removed from either real integration.

### Mixed harness cost

The [six cases](autonomy-mixed.md) retain the same inputs and physical checks. B is `f662e730d` and A is `597355101`. Seven alternating Windows x64 Release process pairs used the same executable path, automatic dispatch and 120 trips per case, discarding the first 20. Each elapsed cell gives median / p95 microseconds from opening to the indicated event across 700 trips. Cases 1 and 2 arrived on all 1,400 attempts per revision. Cases 3 through 6 refused before dispatch on all 2,800 attempts per revision.

| Case | First command B | First command A | Motion B | Motion A | End B | End A |
|---|---:|---:|---:|---:|---:|---:|
| 1 | 908.5/1153.8 | 874.95/1222.5 | 909.85/1156.3 | 876.25/1224 | 977.1/1246.7 | 945.75/1320.9 |
| 2 | 362.3/535 | 352.55/405 | 363.5/536.7 | 353.65/406.5 | 399.5/594.1 | 389.7/463.2 |
| 3 | - | - | - | - | 718.3/861.4 | 691.9/856.9 |
| 4 | - | - | - | - | 116.1/166.1 | 113.9/128.1 |
| 5 | - | - | - | - | 740.5/796.8 | 721.4/823 |
| 6 | - | - | - | - | 712.6/882.7 | 688.1/781.5 |

Allocation counts, peak journey bytes, planning work, source residence, validation calls and submitted effects matched on every pair. In case order these were 461/17137/17912/3256/5/69, 346/12097/7908/3368/5/43, 358/17137/14168/3256/1/0, 174/9585/2578/3368/1/0, 395/17041/14781/3160/0/0 and 464/17153/14603/3272/0/0. Process CPU including warmup measured 468.75/484.375 ms before and 453.125/468.75 ms after. The first case has a wider tail after the change. These measurements do not establish a speedup.

[Before](autonomy-mixed-pilot-before-target.svg) and [after](autonomy-mixed-pilot-after-target.svg) Linux Debug profiles cover 110 trips per case at 399 Hz from main, with 1,181 and 1,164 raw samples. Inclusive / leaf percentages of user CPU period weight were 95.3/0 to 94.7/.1 for advance, 90.6/0 to 90.5/.1 for step, 31.4/.3 to 31/.3 for preparation and 8.6/.3 to 9.4/.6 for validation. No writer was active. No change was made to the search, topology or smoothing policy.

## Cost of the two native consolidations

The [discrete recording protocol](autonomy-auto-trace.md) was repeated with automatic capture enabled on both sides. B is `597355101`. A is the consolidated kernel at `d4d4246c4`. The source of this measurement is the recorded journey and its terminal proof. The underlying map, profiles, actuator, integration interval and workload are identical. These changes do not eliminate a single callback, planner step or receipt.

Windows x64 Release used seven alternating process pairs per language, copying each executable or library to the same absolute path. Elapsed columns show median / p95, starting at opening with a prepared graph. First command includes submission. Motion requires positive observation time. Settlement excludes extracting the Java bytes and offline replay. Both revisions had 2,800 arrivals and 1,400 expected refusals in C++, 420 arrivals and 210 expected refusals in Java. The source is host-owned and reports zero generated source residence.

Native C++ ran 120 trips per case and process, discarding the first 20. Elapsed times are microseconds over 700 trips per cell. Process CPU including warmup measured 62.5/62.5 ms before and 62.5/78.125 ms after. Allocation counts and peak bytes are charged to the journey resource. The 128 KiB caller buffer is separate.

| Case | Version | Command | Motion | End | Allocations | Peak bytes | Work |
|---|---|---:|---:|---:|---:|---:|---:|
| 1 | B | 39.0/47.0 | 40.7/49.0 | 91.1/104.1 | 64 | 8137 | 612 |
| 1 | A | 38.8/49.8 | 40.5/52.1 | 90.8/108.5 | 64 | 8137 | 612 |
| 2 | B | 38.7/46.2 | 40.5/48.5 | 90.5/106.5 | 64 | 8137 | 612 |
| 2 | A | 38.4/44.7 | 40.2/46.9 | 90.2/100.1 | 64 | 8137 | 612 |
| 3 | B | 38.8/46.9 | 40.6/49.0 | 90.6/103.9 | 64 | 8137 | 612 |
| 3 | A | 38.6/45.5 | 40.4/47.3 | 90.8/98.4 | 64 | 8137 | 612 |
| 4 | B | 38.75/44.8 | 40.5/47.3 | 90.6/100.2 | 64 | 8137 | 612 |
| 4 | A | 38.5/45.9 | 40.2/48.4 | 90.6/102.4 | 64 | 8137 | 612 |
| 5 | B | - | - | 22.7/24.7 | 55 | 6089 | 348 |
| 5 | A | - | - | 22.6/26.1 | 55 | 6089 | 348 |
| 6 | B | - | - | 22.1/23.0 | 54 | 6089 | 334 |
| 6 | A | - | - | 22.1/23.0 | 54 | 6089 | 334 |

Java on JDK 25 with batch compilation and tier 1 ran 21 trips per case per JVM, discarding six. Elapsed times and mean thread CPU are milliseconds over 105 trips per cell. Allocated bytes are for the calling thread only. The native recorder reserves 256 KiB and one byte of event scratch separately. No process heap peak was measured.

| Case | Version | Command | Motion | End | Mean CPU | Java bytes | Work |
|---|---|---:|---:|---:|---:|---:|---:|
| 1 | B | 2.302/4.572 | 2.409/4.717 | 5.647/11.264 | 5.06 | 250288/250288 | 756 |
| 1 | A | 2.252/4.832 | 2.374/4.988 | 5.575/10.805 | 5.952 | 250288/250288 | 756 |
| 2 | B | 1.986/2.584 | 2.092/2.693 | 5.149/6.007 | 5.208 | 250616/250664 | 756 |
| 2 | A | 1.989/2.435 | 2.096/2.546 | 5.045/6.023 | 4.762 | 250616/250664 | 756 |
| 3 | B | 2.009/2.562 | 2.116/2.732 | 5.104/6.0 | 5.208 | 251064/251064 | 756 |
| 3 | A | 1.99/2.302 | 2.094/2.409 | 5.071/5.476 | 5.06 | 251064/251064 | 756 |
| 4 | B | 1.958/2.678 | 2.061/2.819 | 5.046/6.059 | 5.208 | 250656/250656 | 756 |
| 4 | A | 1.964/2.342 | 2.07/2.474 | 5.016/5.419 | 4.762 | 250656/250656 | 756 |
| 5 | B | - | - | 1.18/1.32 | 1.19 | 69488/69488 | 436 |
| 5 | A | - | - | 1.187/1.273 | 1.042 | 69488/69488 | 436 |
| 6 | B | - | - | 1.169/1.878 | 0.893 | 66776/66776 | 420 |
| 6 | A | - | - | 1.158/1.646 | 1.042 | 66776/66776 | 420 |

Each successful run still used 34 submissions and 24 checks. The two refusals cost ten checks each with zero submissions. The native trace measured 26,707 bytes for arrivals and 999 bytes for refusals on both revisions. Allocation, planning work, residence and effect counts matched. Median settlement changes are small relative to spread. Tails vary in both directions. The reason to retain this change is a single definition of each rule.

### Sampled CPU

Linux Debug perf sampled user CPU with frame pointers at 399 Hz. C++ profiles start at main and include 800 trips per case. Java profiles use 100 trips per case and start at the first RGN JNI entry, excluding work outside the boundary. Inclusive / leaf percentages use period weights and can overlap. The helper bodies are too small to isolate reliably.

| Family | [C++ B](autonomy-mission-audit-before-captured.svg) | [C++ A](autonomy-mission-audit-after-captured.svg) | [JNI B](autonomy-mission-audit-before-java-captured.svg) | [JNI A](autonomy-mission-audit-after-java-captured.svg) |
|---|---:|---:|---:|---:|
| Raw samples | 1289 | 1321 | 1393 | 1430 |
| Advance | 43.4/.1 | 41.9/.1 | 41.9/0 | 40.9/0 |
| Step | 26.8/.1 | 24.1/.1 | 30.1/0 | 30.7/0 |
| Prepare | 19/1 | 20.7/.9 | 14.9/.2 | 14.8/.2 |
| Validate | 1.2/.1 | .6/.1 | 7.7/.2 | 7/.1 |
| Admit | .2/0 | .3/0 | 0/0 | .1/0 |
| Capture | 0/0 | 0/0 | 1.5/.2 | 1.9/.4 |
| Submit | 0/0 | .1/0 | 36.4/.1 | 35.8/.2 |
| Planar drive | 6/.5 | 7.4/1.1 | 1.2/.1 | 1.5/.2 |
| Trace writer | 13.5/.3 | 11.7/.3 | 1.9/0 | 2.5/0 |
| Field lookup | - | - | 15.7/1.6 | 14.9/2 |
| Method lookup | - | - | 3.9/.2 | 5/.1 |

Planning and validation share the same route as before. No topology generation or smoothing is performed for this fixture. JNI dispatch remains sensitive to callbacks and field lookup. The comparison cannot predict CPU on a game server.
