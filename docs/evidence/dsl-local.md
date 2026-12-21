# Local DSL qualification

A standalone Windows x64 Release consumer found the installed RGNDsl package. It linked the static rgn::dsl target with the installed RGN::Kernel. The existing mixed kernel contract also passed. Both clients used independent pilots, the same geometry, configuration and explicit grants.

| Case | Confirmed effects | Logic work | Physical work | Tracked peak bytes | Tracked allocations |
|---|---:|---:|---:|---:|---:|
| Platform start | 69 | 350 | 69 | 17,137 | 461 |
| Airborne start | 43 | 298 | 43 | 12,097 | 346 |
| Endpoint coverage only | 0 | 206 | 0 | 17,137 | 358 |
| Airborne with endpoint coverage only | 0 | 206 | 0 | 9,585 | 174 |
| Disconnected | 0 | 206 | 0 | 17,041 | 395 |
| Airborne and disconnected | 0 | 206 | 0 | 17,153 | 464 |
| Lease recovery in motion | 69 | 350 | 69 | 17,137 | 461 |
| First frame without work | 69 | 350 | 69 | 17,137 | 461 |
| Already at the observed goal | 0 | 213 | 0 | 9,649 | 101 |

The C++ consumer checks equality with a direct RobotBuilder call at every tick for status, phase, event, navigation issue, failure, physical effects, landing checks, both work counters and tracked allocations. These counters exclude external provider allocations and stack storage. An endpoint-only proof fails validation. A disconnected graph reports no path. Releasing the active lease leaves the same journey in the host. A second start is refused and recovery completes the original movement. Releasing a finished journey frees it and retires the identity.

This first adapter covers a preconfigured local owner with synchronous delivery. It does not select a regional horizon or certify recovery from lost receipts. The test compares behavior and counters. It makes no claim about throughput.

## Java and cross-language replay of observed effects

The Windows x64 bindings JAR supplied the Java client on JDK 25 with JNI checks enabled. The adapter compared each step against the direct binding on two starting domains and three exits. It also checked wrong-thread closure, repeated closure and recovery while moving. All six combinations passed. Both disconnected runs reported no path. Both insufficient coverage runs refused the route. None of those four cases issued a command.

The shared mixed journey comparator matched 112 ordered effects across languages. It checks variant, sequence, command, time, position, velocity, contact support, model revision and release. Time, position and velocity are rounded to millionths. The two language adapters also compare independently with their direct APIs. This establishes equivalence on this fixture only. It does not measure Java allocation or tail latency.

## Java source migration

GroundNavigation, GroundProfile, MixedNavigation and VolumeNavigation moved to the shared DSL tree. No forwarders or split artifacts were introduced. GroundContract, GroundSessionContract, VolumeContract and MixedContract passed twice on the combined JAR, once with previously compiled clients and once with recompiled clients. The forced rebuild after the move reproduced the entire Windows x64 JAR byte for byte (SHA-256 `6af3732c5d5a85e788a53b476e0010253df09bd383845e512f169986540264f6`). The 11 historical class files matched the pre-DSL archive exactly, including all 79 public members. No duplicate class names appeared. The installed consumer and Java comparison passed again on the rebuilt JAR. This qualification covers the local build, not a new Maven publication.

## Acceptance cases

The first nine C++ cases passed in the installed Windows Release consumer. The nine Java cases passed with the Windows Release and WSL Linux Debug JNI libraries. The Linux run used the same Java class files and the local Linux shared object. The direct and DSL clients agreed on the 112 reference effects in each Java run.

| Case | Observable result |
|---|---|
| T01 | The observed start is also the destination. Arrival retains the initial state with no command or physical work. |
| T02 | The airborne pilot begins at velocity (0, 1, 0) without support. Its first command preserves the measured state. The ground pilot starts with measured support. |
| T04 | Both disconnected local variants report no path on the declared graph. The endpoint-only variants fail the coverage check separately. |
| T05 | The first planning frame receives zero work. The native work limit is returned with no dispatch. The same open journey completes on later grants. This result is specific to a resumable planning frame. |
| T15 | The application releases the trip while the driver still owns the body. The host retains the unfinished journey. Recovery completes the same sequence and closing it retires the identity. |

## Driver faults after an applied advance

The two clients in each language share one test scene with independent physical drivers. The second command advances the body before the driver perturbs its response. The driver accepts exactly one reconciliation for that same execution and sequence. A repeated submission fails the test. The tests keep a bounded pair of receipts and never introduce retries in the façade.

| Case | Perturbation | Expected and observed result |
|---|---|---|
| T11 | Return an unknown disposition | Recover the actual receipt. Complete the original 69 effects. |
| T12 | Return the first receipt again for the second command | Ignore the duplicate. Confirm the second command by its original key. |
| T13 | Supply a real second receipt from a completed journey | The same sequence from a different execution is ignored. The new authority continues unchanged. |
| T14 | Request manual control while the second receipt is missing | Reconcile before braking. The third and last effect releases the body at zero velocity. Both Java clients export identical native stop evidence under explicit quotas. |
| Callback failure | Throw after applying the second command | Preserve the Java throwable instance, report the callback failure and reconcile once. Stage-specific diagnostics for T28 remain open. |

On Windows x64 Release all 14 native and 14 Java cases passed. The comparator matched 112 nominal and 279 fault effects at the precision documented above. The four complete fault journeys also matched the nominal ground journey effect by effect. The Java cases also passed with Linux Debug JNI under WSL. The C++ consumer retained the same 17,137-byte tracked peak and 461 allocations on each fault run. The lost, duplicate and late cases used one additional logic credit and one physical credit each. The callback case used one additional physical credit. These are counts on the test fixture, not latency estimates.

## T29 owner thread and callback reentry

The Windows installed C++ consumer passed 17 cases. The Java consumer passed 16 on Windows and with Linux JNI under WSL. Both rejected a foreign thread and attempted access inside the second driver submission. The rejected calls include closing, cancellation, a nested tick and attempting to start or recover the journey. The outer journey retained the same effects and arrived. The C++ consumer additionally destroyed a moved lease on a different thread, then recovered it on the owner thread. The physical driver remained active until normal release.

The [cost comparison](dsl-local-cost.md) covers the four paths before and after the access guard.
