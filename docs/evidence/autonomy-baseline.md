# Autonomy baseline

These observations describe revision `7c99ded39` before changes to the runtime. They cover the existing Robot path and a first review of repeated code. Voyager supplied aggregate measurements in the integration report. Its original host, world capture and per-tick observations were unavailable for replay.

## What the integrator currently owns

The public C++ and Java Robot builders require a mission, a navigation profile and context, a host, registered navigation actions and a movement resource. A caller posts the event, advances the mission, polls actions, supplies observations, applies movement commands and returns receipts. Both the C++ session tests and the Java Robot contract implement that orchestration.

The native Robot already opens the session through the agent request, advances bounded planning, admits or follows the prepared sequence and translates physical results into mission receipts. A standard journey can reuse this path. Capture the terminal observation and its associated ticket before the next action poll releases the completed attempt. Java already carries the arrival in the execution report through JNI. Preserve the existing command and receipt identities across the facade.

The current planar projection takes the desired direction, effective view and settings. It has no history of applied commands. A temporal controller therefore needs a separate per-body state supplied with observed effects. Its first comparison should hold the movement model, view sequence, physical constraints and arrival oracle fixed.

## Native Robot reference

The five Linux Debug contracts passed after rebuilding the navigation session target. They cover profile selection, observed Ground and Volume arrival, stop and restart, resources and isolation. The arrival driver ran another 12 times with the same counters on each run.

| Domain | Planning credits per journey | Execution credits per journey |
|---|---:|---:|
| Ground | 8,969 | 99 |
| Volume | 523,062 | 1,003 |

The [CPU FlameGraph](autonomy-robot-arrival-cpu.svg) covers both journeys per process, including test setup. It profiles the existing C++ driver under WSL. The runs contain no JVM or Voyager callbacks. The two domains exercise different scenarios. Their credits describe the work charged by each scenario.

| Frame present in a sampled stack | Inclusive share of retained period weight |
|---|---:|
| `Robot::nextAction` | 93.27% |
| `MovementSearchSpace::inspect` | 75.00% |
| `Tree::visit` | 45.67% |
| `prepareMovement` | 18.75% |

Each frame is counted at most once per folded stack. Stack shares overlap. The chart suggests separating Volume traversal, incoming candidate enumeration and physical preparation on the next run. It cannot attribute the reported 0.73 s delay or establish a Release speedup.

### Reproduction

1. Reuse the Linux Debug kernel build. Build `rgn.navigation-session-contracts` and run CTest with `-R '^rgn\.robot-'` and `--no-tests=error`. The measured executable had SHA-256 `46ba5db4354f65f291dad3c09f1c3a9a020c2b3ba4f4ea0c0103bc776a546cc4`.
2. Record 12 sequential invocations of `rgn.navigation-session-contracts robot-arrival` under one `perf record --max-size=16M -e cpu-clock:u -F 199 --call-graph dwarf,32768` session. Use a temporary output directory. The capture used Linux tools 6.8.0-151, produced 213 samples including the launcher and occupied 6.780 MB. The preliminary 8 KiB unwind lost parent frames. Use the 32 KiB stack size for comparisons.
3. Pipe `perf script` output through `stackcollapse-perf.pl`. Keep folded stacks whose process name starts with `rgn.` and generate the SVG with `flamegraph.pl --countname 'period weight' --minwidth 1.5`. The pinned FlameGraph revision was `d9fcc272b6a08c3e3e5b7919040f0ab5f8952d65`. The retained chart represents 178 distinct folded stacks. Discard raw captures after checking the output.
4. Repeat with identical build settings and inputs after a runtime change. Measure latency independently in warmed Release runs. For a JNI change, add an equivalent Java workload with Java, native and host frames and compare command and receipt traces.

## Initial duplication review

The scan examined 1,353 tracked source and build files at the baseline revision. It covered C/C++ headers and sources, Java, Python, Kotlin, CMake, shell and PowerShell. It excluded vendor, Recast, generated trees, reference material, fixtures, imported integrations, archived benchmark reports and the Gradle wrapper. The handwritten generators were in scope.

The scan compared ten consecutive trimmed lines, skipping blanks, standalone braces and lines starting with comment markers, asterisks, preprocessor directives, imports, package or using declarations. It merged adjacent matches at a constant offset and ignored overlapping seed matches in the same file. Each pair counts once per contiguous run. A block repeated across three files can produce three pairs. This measures textual repetition and misses renamed or reordered logic.

| Scope | Matching pairs |
|---|---:|
| Native kernel | 14 |
| JNI C++ | 17 |
| Java | 7 |
| C binding | 0 |
| Product and Studio | 1 |
| Tooling | 1 |
| Test directories | 203 |

### Selected findings to guide the semantic audit

| Path or owner | Observation | Decision and verification |
|---|---|---|
| Profile JNI build and request | Two blocks translate the same result and five exception families, then publish work and memory measurements. | Candidate for one private result and failure mapping. Retain the distinct composition statistics and request ownership. Exercise refusals, text errors, allocation failures and successful builds. |
| Java `NativePlan` and `NativeSession` | Registry borrowing, host pass selection and scoped entry around smoothing repeat. | Review a shared dispatch path with owner-specific native calls. Check callback lifetime, reentry and closure on both owners. |
| Java bound search and incremental query | Both close the peer once and preserve a callback diagnostic. | Check first-failure retention, wrong-thread closure and repeated close before sharing any lifetime logic. |
| Static plan and repairable session | Preparation accessors and admission guards match. Both use common prepared smoothing. Partial routes, departures, cancellation and ownership have different lifetimes. | Keep lifecycle decisions local. Review the common admission error mapping separately with stale and post-commit interruption tests. |
| Steering execution overloads | Similar argument lists delegate to the same implementation with different configuration restrictions. | Retain the overloads. They already share the decision logic. |
| Phase and steering world views | Both forward revision, gravity and pose sampling. They validate different phase, coasting, boundary and avoidance obligations. | Preserve the distinct validation contracts. |
| Volume lookup and traversal | Exception conversion and scratch accounting match. The traversals have different outputs. | Review the reporting tail separately. Compare exact credit deltas and memory failures on lookup and visit. |
| Catmull–Rom and gradient descent | Both keep the original suffix when reshaping is refused. Their candidate generation differs. | Preserve separate strategies. Check whether a common pass operation can retain the same cursor and work on refusal. |
| Regional Studio proof and movement source | Some status cases coincide. The source also handles unsupported, missing data, range and phase limits explicitly. | Keep their mappings distinct until every status has an equivalent meaning. |

The [ownership review](autonomy-ownership.md) records the disposition of these families and additional semantic matches. The measured changes cover [Volume traversal](autonomy-volume.md), [profile conversion](autonomy-profile.md) and [optional numeric values](autonomy-optional.md). Keep this baseline separate from later runtime measurements.
