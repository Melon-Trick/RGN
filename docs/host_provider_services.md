# Host provider inspection and collision capture

ABI 1.66 completes the optional `INavigationProvider::inspect` and
`captureMotionConstraint` ports for C/Java host providers. It reuses the existing
inspection snapshot, complete Path transport and trajectory constraint contract.
The query implementation still uses the shared plugin planner adapter; the optional
service decorator forwards queries and metadata without another search algorithm.

Java adds `ProviderSetup.inspection(ProviderInspection)` and
`ProviderSetup.constraint(ProviderConstraint)`. The first receives `InspectionConfig`
and returns `NavigationInspection`. The second receives owned complete `PathData`
and returns an immutable `TrajectoryConstraint`, or null for explicit NOT_SUPPORTED.
A native `RetainedTrajectoryConstraint` can also be returned: native ownership is
shared, so closing its original Java handle does not invalidate the captured oracle.
`BeyondTheStars.retainConstraint(oracle)` exposes the same ownership independently.

C appends `inspect` and `capture_constraint` to `BtsNavigationProviderSettings`.
Callbacks use its retained `user_data`, run synchronously on the requesting native
thread, and must support concurrent const calls. The supplied path handle is borrowed
only during capture: read it through `path_get_data`, never destroy it or retain
its address. `inspection_create` copies validated metadata/geometry;
`constraint_create` copies callbacks and retains their owner. Output handles transfer
to native on every callback return, including errors. Native frees them on failure.
`constraint_retain` creates an independent handle sharing the same immutable oracle.

`BtsTrajectoryConstraint.preferred_room` is an optional tail callback. In Java,
implement `TrajectoryRoomPreference` to supply this soft clearance score. Ordinary
constraints keep the native five-probe default. The score must be finite and within
[0, horizon]; it never certifies collision safety. The borrowed guided-link adapter
and retained provider adapter share one implementation and one callback codec.

Hosts must capture the exact path generation and certify complete swept segments;
these callbacks do not manufacture physics, freshness or collision guarantees.
Unknown/stale paths must be declined. Inspection status and layer availability remain
explicit. Primitive kinds, finite vertices, layer masks, domain and requested output/work
limits are checked. Hosts must honor work/scratch admission before performing their
own work; native cannot retrospectively bound a host allocator or prove its work counter.
Inspection memory and collision snapshots have independent ownership.

Legacy 40-byte provider and collision descriptors remain supported. Optional tails
are read/written only when `struct_size` admits them. Existing dispatch offsets are
unchanged; three functions append at 3080–3096, total 3104 bytes.

Java uses retained callback owners and shared process-lifetime stubs. Exceptions
cannot cross FFM; the calling wrapper restores their cause after native returns.
Retries are not poisoned. Reentrant closure of borrowed resources is rejected.
A checked revision failure that native represents as unavailable remains unavailable;
a successful inspection is not converted into failure merely for that optional revision.

Dynamic plugin registration descriptors still describe planner/query services. A host
that needs these optional ports creates a provider through `provider_create` and
registers it with the Engine, or implements `INavigationProvider` directly in C++.
The editor is a consumer of built-in providers; it does not deserialize executable callbacks.

[Validation](../test/benchmarks/reports/host-services-20260921/README.md).
