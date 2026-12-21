# Studio segment inspection

## Inspect and repeat a journey

1. Open a single-body Ground, Volume or mixed scene. Choose **Inspecter le trajet**. The planner records offers during its usual search. No motion is required to examine the guide.
2. Use the arrows beside **Segment**. Check the model, planned endpoints, route objective, total cost and selected offer. Expand **Offres examinees** for individual scores and physical refusal reasons. Counts include repeated evaluations. A valid score can be zero. The search considers the full path, so the cheapest local edge need not be selected.
3. If smoothing changed the correspondence, use **Lien initial** to browse the original graph separately. For example, the default Volume journey has 11 graph edges and three guide phases. Matching by ordinal alone would attribute the wrong options to the flight.
4. Choose **Pas** or **Executer**. The latest reconciled receipt reports the observed position and speed for that phase. Pending commands, a declined receipt and absent evidence have separate meanings. A model deviation comes from execution checks or a recovery request. A guide line cannot establish an applied effect.
5. On completion, choose **Memoriser ce trajet**. On Ground, choose **Retour**, execute it, then inspect and execute another forward journey. **Effacer la reference** releases the saved run. Ordinary planning releases the current inspection. The reference stays in this workspace until erased, replaced or closed.

The comparison uses the ordered reconciled effects of two independent Studio executions. It checks phase, command sequence and kind, model revision, terminal position and command end time, then receipt status, execution issue, deviation and observed movement state. Comparison is exact for these fields. Absolute observation versions and attempt IDs vary between runs. The first mismatch gives the record ordinal, segment and category. A short prefix is inconclusive until the run ends. Missing observations cannot pass as a complete trace.

For full scenario inputs, host events, timestamps, program data and cross-language replay, use the [Robot recording protocol](../cpp/missions/replay.md). Studio never applies a historical receipt. This test exercises the simulated actuator. It does not qualify Voyager or another host. The inspection panel is native development tooling and has no separate Java controller.

## Design and limits

The [native observer](../cpp/navigation/README.md#inspect-a-graph-decision) receives already evaluated offers and the final path before the source retires. This replaces a second enumeration of the departure, which used additional planning credits and could not explain later phases. The observer cannot veto an offer. The design follows [Boost Graph visitor events](https://www.boost.org/doc/libs/master/libs/graph/doc/html/graph/algorithms/shortest_paths/astar_search.html), [conditional recording](https://opentelemetry.io/docs/specs/otel/trace/api/#isrecording) and [bounded event storage](https://opentelemetry.io/docs/specs/otel/trace/sdk/#span-limits). These are design references. No dependency was added.

Studio uses a separate quota of 4 MiB by default for the current capture, including vector growth. A pinned reference has its own ceiling of the same size and stores numeric evidence only. Fixed control objects and allocator metadata are outside those payload limits. An exhausted capture shows incomplete evidence and cannot become a reference. There is no implicit disk recording. An ordinary search has no trace payload. The C++ class layout changed. Rebuild native consumers against the updated headers.

## Targeted checks

Windows x64 Release and Linux x64 Debug each passed six kernel categories covering movement graphs, resource limits, validity and ranked destinations, plus ten Studio checks covering journeys, controls, resources, links, segment replay, corridor objectives, partial and mixed routing, edit publication and desktop startup arguments.

| Scene | Evaluated offers | Graph edges | Guide phases | Settled effects | Peak diagnostic bytes |
|---|---:|---:|---:|---:|---:|
| Ground | 10,246 | 6 | 6 | 136 | 2,162,688 |
| Volume | 870 | 11 | 3 | 445 | 221,544 |
| Mixed | 871 | 5 | 5 | 69 | 135,168 |

The segment test uses one ordinary run, two independent captures and a one-byte limit for each scene. All 12 runs per platform arrived with equal physical and planning work, objective and terminal movement state within each scene. The capture limit could not stop motion. Mutations of sequence, receipt, observation and length reported the earliest changed record. Ground also checks every selected action against its scored source and target. Volume checks the loss of ordinal correspondence after smoothing.

A separate Linux X11 software-rendered desktop run selected segment 2 during execution and showed 113 scored offers, 28 refusals and applied command 31. A 6,450-frame test saved a Ground reference, executed a return, inspected a second forward run and reached the same result after 19.5 seconds of simulated motion. The displayed observation versions differed as expected.

## Runtime cost

Windows x64 Release, development host without rendering. Run the journey test executable with `profile-corridor-frames model 12` on the retained baseline and current build, then `profile-corridor-frames inspect 12` on the current build. Alternate order, discard the first full series and retain 11 series of 12 Ground and Volume pairs per condition. In total 792 measured journeys arrived. Each series used 4,663,764 planning and 63,168 physical credits with a 22,376-byte search peak. The median process CPU time per series was 281.25 ms before, 281.25 ms after with inspection off and 296.875 ms with inspection on. CPU time includes startup and has coarse resolution.

| Median of per-series median / p95, ms | Before | Off | On |
|---|---:|---:|---:|
| Planning frame | 0.0685 / 0.9027 | 0.06865 / 0.9042 | 0.0706 / 0.9238 |
| Execution frame | 0.0012 / 0.0014 | 0.0013 / 0.0015 | 0.0013 / 0.0023 |
| Ground first command and motion | unavailable | 16.398 / 17.133 | 17.227 / 17.716 |
| Volume first command and motion | unavailable | 2.897 / 3.107 | 2.963 / 3.137 |

Timing starts after scene and journey construction. The first proposal and first displaced observation were visible at the same frame boundary. No subframe latency is inferred. The earlier executable only timed frames. Paired median first-motion overhead was 5.41% on Ground and 2.17% on Volume. Keep inspection opt-in. The benchmark excludes drawing the option list, persistent reference comparison in the UI and JNI. The peaks above cover live diagnostic allocations including transient growth. Allocation call counts and process RSS were not captured.

Linux Debug CPU FlameGraphs cover 18 pairs per condition using frame pointers, 399 Hz and stacks rooted at the corridor journey. Compare [before](autonomy-studio-before.svg), [after without capture](autonomy-studio-after.svg) and [capture enabled](autonomy-studio-enabled.svg). The recordings contained 993, 949 and 1,101 samples. Expansion occupied 81.1%, 82.3% and 82.2% inclusive. Cubic bounds accounted for 37.9%, 40.5% and 38.7% inclusive, with 3.9%, 4.2% and 5.7% exclusive. Offer recording accounted for 4.7% inclusive and 0.3% exclusive with capture enabled. These nested shares cannot be added. No extra physical preparation is needed for display.
