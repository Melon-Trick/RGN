# RGN DSL

This directory contains the shared façade contracts for the native and Java clients. The kernel, JNI transport and Studio stay in their existing modules. An application describes a world, a body, a driver and an intention. Only the native execution owner can advance a physical command.

## Delivery

Start with the [operations and ownership map](contracts/operations/README.md). Check [capability resolution](contracts/capabilities/README.md) before choosing a backend. Keep [diagnostics](contracts/diagnostics/README.md) separate from the decision and respect [compatibility](contracts/compatibility/README.md).

- [x] Lot 0. Map 48 design cases to their owners, inputs and observable results.
- [ ] Lot 1. Qualify an observed journey from the four public clients.
- [ ] Lot 2. Explain failures and classify the first divergence.
- [ ] Lot 3. Resolve profiles, movement generation and reach.
- [ ] Lot 4. Qualify transfers and multi-anchor destination ranking.
- [ ] Lot 5. Verify following, control guards and calibration.
- [ ] Lot 6. Stream, stage and repair while retaining the journey identity.
- [ ] Lot 7. Coordinate independent authorities through explicit permissions.
- [ ] Lot 8. Reconcile partially applied missions and group actions.
- [ ] Lot 9. Qualify portable traces and inspection tools.
- [ ] Lot 10. Verify installation, migration and the published package.

Run `python -B dsl/conformance/check.py` from the repository root. The optional `--java-api BEFORE AFTER` compares the original public Java DSL declarations and JVM descriptors between class directories or JARs using the same JDK. It deliberately accepts new members. Pair this check with original compiled clients to exercise resource lifetimes. An inventory check alone never certifies runtime behavior.
