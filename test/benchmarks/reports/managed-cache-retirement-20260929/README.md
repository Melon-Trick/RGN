# Managed cache retirement

ARCH-001, 29 September 2026. The managed provider retains immutable corridor
snapshots from host providers. Their shared owners may have host deleters.
The original implementation destroys those owners under the retention mutex;
a deleter consulting cache statistics deadlocks.

Eleven separate processes time out after three seconds before the fix. The same
cases pass after the fix: invalidation, persistent allocation refusal during
invalidation, provider revision change, local capacity eviction, reserve/resize/
reclaim of the shared ledger, global cache pressure, provider destruction,
reentrant insertion of the pending key, and repeated refill during eviction.
The latter two also check that the surviving entry is a cache hit and not a
duplicate. The superseded caller-owned result is destroyed separately, outside
the cache lock; its deleter correctly sees the newly inserted cache entry.

The test builds valid surface snapshots and verifies published cache counters
inside the deleter. The no-allocation case keeps allocation failure armed during
all retirement and callbacks. The old `managed-cache` contract also passes with
the replacement object. No route/performance improvement is claimed. The coherent common checkpoint
`build/plan-team/managed-retirement/20260929-113647-0c937897` passes all 12 tests
(the eleven regressions and old managed-cache contract), 10.97 seconds including
its build and test steps. Both changed translation units pass repository clang-tidy.

Retirement transfers list nodes without allocation, updates counters/recency
under the lock, then releases host owners outside it. Actual leases must be
freed before retrying admission. After each callback, optional admission checks
its epoch, duplicate key and both cache limits again. Each pressure operation
retires at most its initially observed number of entries, preventing an unbounded
loop when a reentrant callback continually refills caches. Destructor retirement
prevents a callback from publishing a new entry in the departing provider.
Callbacks must not destroy an actively executing provider or its retained state.

Reproduction sources and frozen before/after implementations are in
`build/plan-team/architecture-review/managed-retirement/`; `proof.py` compiles
the same permanent tests against each implementation and matching private header,
then links the configured native archive. The explicit object overrides only
that implementation. The permanent target is
`beyond-the-stars.managed-cache-retirement`; [results.json](results.json) retains
all negative and positive runs.
