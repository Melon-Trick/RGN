package fr.vriege.beyondthestar.navigation.coordination;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import fr.vriege.beyondthestar.runtime.ExecutionControl;
import fr.vriege.beyondthestar.runtime.RetainedMemoryBudget;
import java.util.Objects;
import java.util.function.Consumer;

/** Native physical CBS work limits. No planning algorithm executes in Java.
 * @param maximumNodes admitted high-level search nodes
 * @param maximumExpansions bounded trajectory comparisons and low-level work
 * @param maximumBytes local admitted search storage
 * @param memoryBudget optional shared native admission ledger
 * @param execution native cancellation and deadline shared by preparation and admission */
public record ReservationCbsConfig(
        long maximumNodes,
        long maximumExpansions,
        long maximumBytes,
        RetainedMemoryBudget memoryBudget,
        ExecutionControl execution) {
    /** Preserves the original four-field configuration constructor.
     * @param maximumNodes admitted search nodes
     * @param maximumExpansions bounded search work
     * @param maximumBytes admitted local storage
     * @param memoryBudget optional shared ledger */
    public ReservationCbsConfig(
            long maximumNodes, long maximumExpansions, long maximumBytes, RetainedMemoryBudget memoryBudget) {
        this(maximumNodes, maximumExpansions, maximumBytes, memoryBudget, ExecutionControl.defaults());
    }
    /** Validates positive native limits. */
    public ReservationCbsConfig {
        Objects.requireNonNull(execution);
        if (memoryBudget != null && execution.memoryBudget() != null && memoryBudget != execution.memoryBudget())
            throw new IllegalArgumentException("CBS requires a single shared ledger");
        if (maximumNodes <= 0 || maximumExpansions <= 0 || maximumBytes <= 0)
            throw new IllegalArgumentException("positive CBS limits required");
    }
    /** Native default limits.
     * @return default CBS configuration */
    public static ReservationCbsConfig defaults() {
        return new ReservationCbsConfig(
                NavigationDefaults.Runtime.ReservationCbs.MAXIMUM_NODES,
                NavigationDefaults.Runtime.ReservationCbs.MAXIMUM_EXPANSIONS,
                NavigationDefaults.Runtime.ReservationCbs.MAXIMUM_BYTES,
                null);
    }
    /** Configure native limits fluently.
     * @param configure edits
     * @return immutable validated configuration */
    public static ReservationCbsConfig configure(Consumer<ReservationCbsSetup> configure) {
        var setup = new ReservationCbsSetup();
        Objects.requireNonNull(configure).accept(setup);
        return setup.settings();
    }
}
