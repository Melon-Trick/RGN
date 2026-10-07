package fr.vriege.rgn.internal.coordination.reservation;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.rgn.internal.calls.NativeFunctions;
import fr.vriege.rgn.internal.execution.NativeExecutionControl;
import fr.vriege.rgn.internal.framework.abi.NativeAbi;
import fr.vriege.rgn.internal.framework.memory.NativeStructures;
import fr.vriege.rgn.navigation.coordination.ReservationCbsConfig;
import fr.vriege.rgn.navigation.coordination.ReservationRecoveryConfig;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.function.Supplier;

/** Transport and synchronous lifetime of the shared native CBS admission ledger. */
public final class NativeReservationCbs {
    private NativeReservationCbs() {}

    public static MemorySegment write(Arena arena, ReservationCbsConfig config) {
        var result = NativeStructures.structure(arena, NativeAbi.ReservationCbsSettings.SIZE);
        result.set(JAVA_LONG, NativeAbi.ReservationCbsSettings.MAXIMUM_NODES, config.maximumNodes());
        result.set(JAVA_LONG, NativeAbi.ReservationCbsSettings.MAXIMUM_EXPANSIONS, config.maximumExpansions());
        result.set(JAVA_LONG, NativeAbi.ReservationCbsSettings.MAXIMUM_BYTES, config.maximumBytes());
        result.set(
                JAVA_INT,
                NativeAbi.ReservationCbsSettings.SEARCH_ALGORITHM,
                config.searchAlgorithm().nativeValue());
        result.set(
                JAVA_DOUBLE,
                NativeAbi.ReservationCbsSettings.MAXIMUM_OBJECTIVE_FACTOR,
                config.maximumObjectiveFactor());
        return result;
    }

    public static <T> T borrow(
            NativeFunctions functions,
            ReservationRecoveryConfig config,
            Supplier<T> operation,
            NativeReservationRecovery.Buffers... buffers) {
        var cbs = config.cbsSettings();
        var execution = cbs.execution();
        if (execution.memoryBudget() == null && cbs.memoryBudget() != null)
            execution = execution.memory(cbs.memoryBudget());
        return NativeExecutionControl.withControl(functions, execution, handle -> {
            for (var buffer : buffers)
                buffer.cbsSettings().set(ADDRESS, NativeAbi.ReservationCbsSettings.EXECUTION, handle);
            return operation.get();
        });
    }
}
