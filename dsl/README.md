# RGN DSL

This directory contains the shared façade contracts for the native and Java clients. The kernel, JNI transport and Studio stay in their existing modules. An application describes a world, a body, a driver and an intention. Only the native execution owner can advance a physical command.

## Delivery

Start with the [operations and ownership map](contracts/operations/README.md). Check [capability resolution](contracts/capabilities/README.md) before choosing a backend. Keep [diagnostics](contracts/diagnostics/README.md) separate from the decision and respect [compatibility](contracts/compatibility/README.md).

The [project objective](../objectif.md) tracks delivery. The [scenario inventory](conformance/scenarios/cases.csv) describes acceptance criteria.

Run `python -B dsl/conformance/check.py` from the repository root. The optional `--java-api BEFORE AFTER` compares the original public Java DSL declarations and JVM descriptors between class directories or JARs using the same JDK. It deliberately accepts new members. Pair this check with original compiled clients to exercise resource lifetimes. An inventory check alone never certifies runtime behavior.
