package fr.vriege.rgn.navigation.coordination;

import fr.vriege.rgn.internal.configuration.NavigationDefaults;
import fr.vriege.rgn.runtime.ExecutionControl;
import fr.vriege.rgn.runtime.RetainedMemoryBudget;
import java.util.Objects;
import java.util.function.Consumer;

/** Native physical CBS work limits. No planning algorithm executes in Java.
 * @param maximumNodes admitted high-level search nodes
 * @param maximumExpansions bounded trajectory comparisons and low-level work
 * @param maximumBytes local admitted search storage
 * @param memoryBudget optional shared native admission ledger
 * @param execution native cancellation and deadline shared by preparation and admission
 * @param searchAlgorithm explicit native search family
 * @param maximumObjectiveFactor finite factor at least one; exact requires one */
public record ReservationCbsConfig(
        long maximumNodes,
        long maximumExpansions,
        long maximumBytes,
        RetainedMemoryBudget memoryBudget,
        ExecutionControl execution,
        ReservationCbsSearchAlgorithm searchAlgorithm,
        double maximumObjectiveFactor) {
    /** Preserves the five-field constructor with exact search and factor one.
     * @param maximumNodes admitted search nodes
     * @param maximumExpansions bounded search work
     * @param maximumBytes admitted local storage
     * @param memoryBudget optional shared ledger
     * @param execution shared execution control */
    public ReservationCbsConfig(
            long maximumNodes,
            long maximumExpansions,
            long maximumBytes,
            RetainedMemoryBudget memoryBudget,
            ExecutionControl execution) {
        this(
                maximumNodes,
                maximumExpansions,
                maximumBytes,
                memoryBudget,
                execution,
                ReservationCbsSearchAlgorithm.EXACT,
                1.);
    }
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
        Objects.requireNonNull(searchAlgorithm);
        if (!Double.isFinite(maximumObjectiveFactor)
                || maximumObjectiveFactor < 1.
                || (searchAlgorithm == ReservationCbsSearchAlgorithm.EXACT && maximumObjectiveFactor != 1.))
            throw new IllegalArgumentException("invalid CBS objective factor");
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
                null,
                ExecutionControl.defaults(),
                ReservationCbsSearchAlgorithm.fromNative(NavigationDefaults.Runtime.ReservationCbs.SEARCH_ALGORITHM),
                NavigationDefaults.Runtime.ReservationCbs.MAXIMUM_OBJECTIVE_FACTOR);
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
