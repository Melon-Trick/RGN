# RGN DSL

This directory contains the shared façade contracts for the native and Java clients. The kernel, JNI transport and Studio stay in their existing modules. An application describes a world, a body, a driver and an intention. Only the native execution owner can advance a physical command.

## Local C++ client

Install RGNKernel, then configure and install `dsl/cpp` with that prefix on CMake's search path. Consumers use `find_package(RGNDsl CONFIG REQUIRED)`, link `rgn::dsl` and include `<rgn/dsl/runtime.h>`. A preconfigured LocalHost supplies one mission identity, body, profile, context, sensors, synchronous driver, limits, startup grant and initial mission time.

```cpp
auto engine = rgn::runtime().host(host).build().value();
auto robot = engine.robot(host.body()).build().value();
return robot.travelTo(destination).start().value();
```

Check each result before extracting its value in production. Pass one borrowed frame per observation to `trip.tick(frame)`. Call `trip.cancel()` to request cancellation and continue ticking through settlement. Dropping the handle releases only the lease. Call `host.recover()` to regain it. Keep the host alive and use a fresh mission identity for a new trip.

## Local Java client

The existing bindings JAR supplies `rgn.dsl.Rgn`. Load its matching native library and configure a LocalHost with the same inputs. Return the trip to the host's observation loop.

```java
try (var engine = Rgn.runtime().host(host).build().orThrow();
     var robot = engine.robot(host.body()).build().orThrow()) {
    return robot.travelTo(destination).start().orThrow();
}
```

Engine and robot handles can close independently. Use the trip on its owner thread. Inspect `status()`, `value()` and `cause()` before calling `orThrow()` when refusals are expected. Pass `Frame` with mission time in nanoseconds, the observation, model step, work grant and optional avoidance data. Closing an unfinished trip leaves its journey in the host. Call `host.recover().orThrow()` to continue it. Closing a finished trip retires that mission identity. The application remains responsible for the profile and context.

## Delivery

Start with the [operations and ownership map](contracts/operations/README.md). Check [capability resolution](contracts/capabilities/README.md) before choosing a backend. Keep [diagnostics](contracts/diagnostics/README.md) separate from the decision and respect [compatibility](contracts/compatibility/README.md).

The [project objective](../objectif.md) tracks delivery. The [scenario inventory](conformance/scenarios/cases.csv) describes acceptance criteria.

Configure `dsl/conformance/adapters/cpp` against the installed packages, then build it. To compare all four clients, run the following with the kernel build directory, consumer build directory, compiled binding contract classes, bindings JAR, native library and JDK from the same build environment.

```sh
python -B dsl/conformance/local.py --kernel "$KERNEL" --consumer "$CONSUMER" \
    --classes "$CONTRACT_CLASSES" --jar "$JAR" --jni "$JNI" --jdk "$JAVA_HOME"
```

Run `python -B dsl/conformance/check.py` from the repository root. The optional `--java-api BEFORE AFTER` compares the original public Java DSL declarations and JVM descriptors between class directories or JARs using the same JDK. It deliberately accepts new members. Pair this check with original compiled clients to exercise resource lifetimes. An inventory check alone never certifies runtime behavior.
