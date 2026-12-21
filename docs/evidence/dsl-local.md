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

The C++ consumer checks equality with a direct RobotBuilder call at every tick for status, phase, event, navigation issue, failure, physical effects, landing checks, both work counters and tracked allocations. These counters exclude external provider allocations and stack storage. An endpoint-only proof fails validation. A disconnected graph reports no path. Releasing the active lease leaves the same journey in the host. A second start is refused and recovery completes the original movement. Releasing a finished journey frees it and retires the identity.

This first adapter covers a preconfigured local owner with synchronous delivery. It does not select a regional horizon or certify recovery from lost receipts. The test compares behavior and counters. It makes no claim about throughput.

## Java and cross-language replay of observed effects

The Windows x64 bindings JAR supplied the Java client on JDK 25 with JNI checks enabled. The adapter compared each step against the direct binding on two starting domains and three exits. It also checked wrong-thread closure, repeated closure and recovery while moving. All six combinations passed. Both disconnected runs reported no path. Both insufficient coverage runs refused the route. None of those four cases issued a command.

The shared mixed journey comparator matched 112 ordered effects across languages. It checks variant, sequence, command, time, position, velocity, contact support, model revision and release. Time, position and velocity are rounded to millionths. The two language adapters also compare independently with their direct APIs. This establishes equivalence on this fixture only. It does not measure Java allocation or tail latency.

## Java source migration

GroundNavigation, GroundProfile, MixedNavigation and VolumeNavigation moved to the shared DSL tree. No forwarders or split artifacts were introduced. GroundContract, GroundSessionContract, VolumeContract and MixedContract passed twice on the combined JAR, once with previously compiled clients and once with recompiled clients. The forced rebuild after the move reproduced the entire Windows x64 JAR byte for byte (SHA-256 `6af3732c5d5a85e788a53b476e0010253df09bd383845e512f169986540264f6`). The 11 historical class files matched the pre-DSL archive exactly, including all 79 public members. No duplicate class names appeared. The installed consumer and Java comparison passed again on the rebuilt JAR. This qualification covers the local build, not a new Maven publication.
