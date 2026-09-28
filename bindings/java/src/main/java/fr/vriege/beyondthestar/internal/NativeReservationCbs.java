package fr.vriege.beyondthestar.internal;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.navigation.coordination.ReservationCbsConfig;
import fr.vriege.beyondthestar.navigation.coordination.ReservationRecoveryConfig;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.function.Supplier;

/** Transport and synchronous lifetime of the shared native CBS admission ledger. */
public final class NativeReservationCbs {
    private NativeReservationCbs() {}

    static MemorySegment write(Arena arena, ReservationCbsConfig config) {
        var result = NativeMemory.structure(arena, NativeAbi.ReservationCbsSettings.SIZE);
        result.set(JAVA_LONG, NativeAbi.ReservationCbsSettings.MAXIMUM_NODES, config.maximumNodes());
        result.set(JAVA_LONG, NativeAbi.ReservationCbsSettings.MAXIMUM_EXPANSIONS, config.maximumExpansions());
        result.set(JAVA_LONG, NativeAbi.ReservationCbsSettings.MAXIMUM_BYTES, config.maximumBytes());
        return result;
    }

    static <T> T borrow(
            NativeFunctions functions,
            ReservationRecoveryConfig config,
            Supplier<T> operation,
            NativeReservationRecovery.Buffers... buffers) {
        var budget = config.cbsSettings().memoryBudget();
        if (budget == null) return operation.get();
        return budget.borrow(functions, handle -> {
            for (var buffer : buffers) {
                buffer.cbsSettings().set(ADDRESS, NativeAbi.ReservationCbsSettings.MEMORY_BUDGET, handle);
            }
            return operation.get();
        });
    }
}
