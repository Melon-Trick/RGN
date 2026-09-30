package fr.vriege.beyondthestar.internal.coordination.reservation;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.execution.NativeExecutionControl;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.navigation.coordination.ReservationCbsConfig;
import fr.vriege.beyondthestar.navigation.coordination.ReservationRecoveryConfig;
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
