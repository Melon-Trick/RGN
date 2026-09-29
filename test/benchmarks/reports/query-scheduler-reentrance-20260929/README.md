# Query scheduler ownership

Baseline sources/private queue headers: `8fa2b28c30eb833105a83b9c2c48dddc525f643f`. Both variants used the same regression source and configured Windows ARM64 LLVM-MinGW native-dev compiler. The baseline scheduler/queue objects were compiled separately, so rebuilding the shared archive cannot silently replace this baseline. Other components link the common native archive; this is not a complete independent baseline rebuild.

Four corrected cases pass. Before correction, shutdown and failed admission deadlock (each process stopped after four seconds), while shutdown under persistent allocation failure terminates on an uncaught bad_alloc. Queue-capacity refusal passes both variants and remains a characterization case.

The regression holds a running worker on an event barrier, fills pending snapshots with host deleters, and checks reentrant stats/submission and publication of all pending terminal handles before releases. The allocation sweep retains one pending slot before injecting a second admission, exercising actual heap growth as well as control/cancellation/map allocation. No coverage threshold was reduced.

`PriorityWorkQueue::takeAll` transfers complete payload ownership in dequeue order without allocating. The queue retains its allocator; removal itself invokes no host callbacks. `push` borrows an rvalue until vector admission succeeds. Query admission rolls back active metadata on failure and releases prepared ownership after unlocking. Shutdown publishes all cancellation states, then calls event sinks and releases payloads before joining workers. Its own cleanup uses empty diagnostics and no new allocation; a host event sink remains responsible for its noexcept contract.

Regression: `native/tests/query_scheduler_reentrance_tests.cpp` with cases `shutdown`, `allocation-free`, `admission`, `capacity`; link the existing `native/tests/src/allocation_failure.cpp`. EngineScheduler selective cancellation is a separate remaining migration; this result does not claim to fix that caller.
