package fr.vriege.beyondthestar.internal.planning.compute;

import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.navigation.world.ComputeBackend;
import fr.vriege.beyondthestar.navigation.world.ComputeCapabilities;
import fr.vriege.beyondthestar.navigation.world.IncrementalAlgorithm;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.lang.foreign.Arena;
import java.util.Objects;

/** Native admission transport. */
public final class NativeCompute {
    private NativeCompute() {}

    public static ComputeCapabilities capabilities(
            NativeFunctions runtime, ComputeBackend backend, IncrementalAlgorithm algorithm) {
        Objects.requireNonNull(backend);
        Objects.requireNonNull(algorithm);
        try (var arena = Arena.ofConfined()) {
            var result = NativeStructures.structure(arena, NativeAbi.ComputeCapabilities.SIZE);
            runtime.compute().computeCapabilities(backend.ordinal(), algorithm.ordinal(), result);
            int flags = result.get(JAVA_INT, NativeAbi.ComputeCapabilities.FLAGS);
            return new ComputeCapabilities(
                    backend,
                    algorithm,
                    NativeStatus.fromNative(result.get(JAVA_INT, NativeAbi.ComputeCapabilities.STATUS)),
                    (flags & 1) != 0,
                    (flags & 2) != 0,
                    (flags & 4) != 0,
                    result.get(JAVA_LONG, NativeAbi.ComputeCapabilities.MAXIMUM_STORAGE_BYTES),
                    result.getString(NativeAbi.ComputeCapabilities.DEVICE),
                    result.getString(NativeAbi.ComputeCapabilities.MESSAGE));
        }
    }
}
