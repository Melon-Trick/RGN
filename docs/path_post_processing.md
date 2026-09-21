# Standalone path post-processing

`NavigationPathPostProcessor` is the shared native implementation for segment
evaluation, consecutive-segment validation and single-Volume path optimization.
ABI 1.67 exposes these operations on retained `BtsSpatialQueries`; Java exposes
them on `SpatialQueries`. No search or smoothing algorithm is copied into a binding.

```java
try (var source = volume.spatialQueries()) {
    var segment = source.evaluateSegment(start, end, q -> q.radius(0.4f));
    var validation = source.validatePath(path, q -> q.radius(0.4f));
    try (var processed = source.processPath(path, q -> q.radius(0.4f))) {
        // Independently owned path with native post-processing counters.
    }
}
```

The existing `PathQuery` and `QuerySetup` carry traversal/post-processing policies
and callbacks through the shared query codec. Segment evaluation uses the query
endpoints; the other operations use the supplied path points. Processing copies
the input before invoking the native optimizer, preserving it on success and failure.
Invalid requests fail before replacing value outputs. A native processing refusal
returns `NOT_READY` with no result handle. Callback exceptions retain their Java
cause and any intermediate result is released.

A Volume source stays live; serialize edits with calls. A captured Volume provider
retains its generation. Both outlive the original source handles. Ground and Surface
explicitly refuse this standalone Volume service. Paths containing provider topology
or discontinuities are refused by the optimizer; use the MotionPlan workflow for
those paths and action boundaries.

Validation checks consecutive geometric segments. It does not certify source
revisions, topology, actions or physical execution. A singleton has no segments
to check. The evaluator reports collision validity, cost, minimum clearance and
sample count. These operations use the native sampling policy; search expansion,
search deadlines and search observers do not become post-processing work budgets.
MotionPlan fitting and its host smoothing strategies remain a separate shared port.

[Retained validation](../test/benchmarks/reports/postprocess-api-20260921/README.md)
covers native/C equality, both directions, edited and captured worlds, ownership,
callback failure, topology refusal and the old/new ABI probe.
