# Studio avoidance runtime

`IAvoidanceRuntime` owns a native solver and exposes its `ILocalAvoidance` port.
Optional physical and asynchronous capability ports are queried on that solver,
not on an unrelated adapter object. Their identity and lifetime stay native.

`step(volume)` is the Studio composition boundary for bounded stepping. A null
volume requests an ordinary step. An implementation unable to perform a requested
bounded step must refuse it. `createOrcaRuntime` chooses the current native ORCA
adapter; it does not copy ORCA or introduce a new public SDK mode.

The Runner serializes access and cancels/joins outstanding work before reset or
destruction. This module cannot include Runner, Document or Application. Its
standalone target links only the native SDK, without scene, Jolt or graphics.

To add another adapter, implement this port and choose its factory in the
composition. Reuse the native solver's capability contracts. Compare both bounded
and unbounded behavior with the native implementation and replay Studio's physical
and asynchronous consumers; a wrapper with unsupported capabilities must report
those limits instead of returning a fabricated success.
