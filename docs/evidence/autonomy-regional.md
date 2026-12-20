# Regional navigation before Robot integration

The Windows x64 Release baseline passed 21 targeted CTest cases after the planar controls change. Each row lists the exact suffixes used with its test family.

| Family | Cases | Scope |
|---|---|---|
| rgn.regional-movement | rolling, handoff, handoff-refusals, handoff-budget | Transfer a window under a bounded residence allowance and refuse invalid transfers. |
| rgn.native-regional | renew-ground, renew-volume, renew-refusals, renew-revoked | Renew frontier permissions and handle revocation. |
| rgn.native-regional | restart-ground, restart-volume, restart-refusals, restart-stationary | Restart from an observed stop or reject the departure. |
| rgn.native-regional | streaming-pressure, streaming-revision-barrier, streaming-revision-leases, streaming-recovery-ground, streaming-recovery-volume | Bound concurrent demand, preserve pinned detail and resume after data becomes available. |
| rgn.joined-movement | regional-relay, regional-revoked, regional-streamed, regional-streamed-profile | Relay across joined providers and check revocation and streamed composition. |

The [regional API](../cpp/coordination/README.md) already separates route selection, data acquisition, physical refinement and execution. A regional plan can stage one successor on the current execution. The streaming service accepts an awaited key and ordered corridor and retains the cache leases needed by active work.

The [standard Robot journey](../cpp/missions/journey.md) resolves an endpoint pair and records success when its session has arrival evidence, released authority and no pending command. Passing a local endpoint as the mission goal would make local completion indistinguishable from destination completion. The tests above exercise regional primitives. They do not prove that the standard Robot journey keeps one global destination or manages recovery across a sequence of windows.
