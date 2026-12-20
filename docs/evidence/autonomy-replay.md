# Robot replay evidence

## First divergence in the existing fixtures

The Robot parity harness compares emitted records in order. It checks the reference fixture's shape, sequence or tick keys and completion before accepting equality. This catches two runs that stopped at the same incomplete prefix. It reports the first differing row (one-based), field and values. Extra or missing trailing records include the first unmatched record. It never searches ahead for a similar command.

For example, changing a continuation permit from 2 to 42 on the second regional row and dropping the third row gives `row 2, permit: expected '2', got '42'`. The earlier error takes priority over the later truncation.

Windows x64 and Linux x64 under WSL each passed five negative-control tests with `python -B tools/test/test_mission_parity.py`. The cases cover an earlier change followed by truncation, swapped records, both length directions, identical incomplete traces and a missing completion or release signal. The normal comparator also passed all three fixture families on each platform.

| Fixture | Compared records | Precision of recorded values |
|---|---:|---|
| Local Robot | 18 commands and receipts plus completion | Position and time scaled by one million |
| Regional Robot | 54 commands and observations | Six decimal places for position, time and speed, with the [sensor model](autonomy-regional.md#java-regional-journeys) |
| Planar drive | 2,520 decisions | Axes and turn rate scaled by one billion |

This checks the emitted columns of the current fixtures. A field difference identifies where the outputs first differ. It cannot determine the causal input or reconstruct an unrecorded world. The native engine, JNI and Java runtime are unchanged by this diagnostic. A versioned input capture and a separately identified closed-loop actuator remain necessary for portable replay.
