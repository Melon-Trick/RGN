package fr.vriege.rgn.internal.coordination.cbs;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.rgn.internal.calls.NativeFunctions;
import fr.vriege.rgn.internal.execution.NativeExecutionControl;
import fr.vriege.rgn.internal.framework.abi.NativeAbi;
import fr.vriege.rgn.internal.framework.memory.NativeStructures;
import fr.vriege.rgn.navigation.coordination.ReservationCbsConfig;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.function.Supplier;

/** Transport and synchronous lifetime of the shared native CBS admission ledger. */
public final class NativeCbsQuery {
    private NativeCbsQuery() {}

    public static MemorySegment write(Arena arena, ReservationCbsConfig config) {
        var result = NativeStructures.structure(arena, NativeAbi.ReservationCbsSettings.SIZE);
        result.set(JAVA_LONG, NativeAbi.ReservationCbsSettings.MAXIMUM_NODES, config.maximumNodes());
        result.set(JAVA_LONG, NativeAbi.ReservationCbsSettings.MAXIMUM_EXPANSIONS, config.maximumExpansions());
        result.set(JAVA_LONG, NativeAbi.ReservationCbsSettings.MAXIMUM_BYTES, config.maximumBytes());
        result.set(
                JAVA_INT,
                NativeAbi.ReservationCbsSettings.BUDGET_MODE,
                config.budgetMode().nativeValue());
        result.set(JAVA_DOUBLE, NativeAbi.ReservationCbsSettings.MAXIMUM_SECONDS, config.maximumSeconds());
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

    /**
     * Borrow one execution ledger for a synchronous native operation and all its CBS settings.
     * The caller owns the settings segments and keeps them alive throughout the operation.
     */
    public static <T> T borrow(
            NativeFunctions functions, ReservationCbsConfig config, Supplier<T> operation, MemorySegment... settings) {
        var execution = config.execution();
        if (execution.memoryBudget() == null && config.memoryBudget() != null)
            execution = execution.memory(config.memoryBudget());
        return NativeExecutionControl.withControl(functions, execution, handle -> {
            for (var segment : settings) segment.set(ADDRESS, NativeAbi.ReservationCbsSettings.EXECUTION, handle);
            return operation.get();
        });
    }
}
