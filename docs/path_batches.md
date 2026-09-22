# Native path batches

`NavigationPathBatch` groups complete path requests against one retained
`INavigationProvider`. Ground, Volume, Surface and host providers use the same
orchestration and their existing search algorithms. The batch does not implement
MAPF, reservations, avoidance or agent execution.

```cpp
NavigationPathBatch batch(provider,
    NavigationPathBatchSettings{}.queries(128).resultBytes(16 * 1024 * 1024).workers(4));
batch.add(start, goal, options);
batch.add(goal, start, options);
batch.execute();
const PathResult* first = batch.result(0);
```

In Java, capture a provider from a Volume or Ground mesh, obtain a Surface tile
provider, or use a host provider:

```java
try (var provider = ground.captureProvider();
     var batch = provider.batch(List.of(PathQuery.between(start, goal),
                                       PathQuery.between(goal, start)),
         b -> b.maximumQueries(128).maximumResultBytes(16 * 1024 * 1024).workerCount(4))) {
    batch.execute();
    try (var entry = batch.result(0)) {
        if (entry.status() == PathResultStatus.SUCCESS) {
            var route = entry.path().orElseThrow();
            // Consume the owned path through the usual navigation services.
        }
    }
}
```

The C ABI 1.68 exposes `bts_navigation_batch_create`, `batch_add`, `batch_execute`,
`batch_cancel`, `batch_count`, `batch_result`, `batch_destroy` and
`bts_navigation_ground_capture_provider`. Create retains the source; add converts
and retains the complete query policy. Execute makes one native call for the
whole batch. Results use the existing `BTS_PATH_*` outcomes, preserving partial
routes. A returned C path is independently owned and must be destroyed.

Execution is synchronous and one-shot. A bounded number of workers share an
atomic work index; results always retain their input indices. The default is one
worker. Increasing it requires thread-safe providers, observers and host policies.
Only cancellation may overlap another batch operation. Java rejects conflicting
operations; callers of C/C++ serialize them and destroy the batch after execution
returns. Cancellation composes with each query's existing cancellation and deadline;
it is cooperative, so a host callback must return for execution to finish.

The checked provider revision is read before and after the whole batch. Missing
or changed revisions discard every route as `STALE_VOLUME`; this prevents mixed
generation successes. A provider must honor its monotonic, non-reused revision
contract. Revision zero retains its existing immutable meaning. Capture snapshots
for mutable worlds; the batch does not freeze an arbitrary host provider.
Native standalone Ground builds must remain externally serialized against queries,
as before; the captured C/Java Ground mesh is immutable. Concurrent const Ground
queries now lease exclusive scratch and allocate private scratch on contention,
including reentrant callbacks. An available query or retained budget admits that
extra scratch before allocation; refusal is `BUDGET_EXCEEDED`.

Admission limits request count and requires space for native result headers.
The result budget is divided equally among requests, making acceptance independent
of worker completion order. Oversized results are discarded as `BUDGET_EXCEEDED`.
The budget accounts for path capacities and corridor payloads conservatively;
it excludes request staging, worker stacks, allocators and search scratch. A result
is checked after the backend returns, so this is not a peak-memory guarantee.
Use the existing per-query limits for search work and scratch admission.

Invalid native input requests, backend exceptions, cancellation, deadlines and
search failures remain per-entry outcomes; malformed C structures are rejected
at admission. Java callback exceptions executed on workers become native outcomes,
as with asynchronous queries. The public standalone batch does not start Engine
agents or replace the editor runner. Grouped Engine requests and editor batch
controls remain separate consumer work under PLAN-001.

Validation: `beyond-the-stars.path-batch`, the existing edited Recast corpus tests,
and `JavaPathBatchTest`. Compare timings on representative workloads before
increasing workers: worker startup and concurrent queries can outweigh parallelism
for short routes. No universal speedup is promised.
