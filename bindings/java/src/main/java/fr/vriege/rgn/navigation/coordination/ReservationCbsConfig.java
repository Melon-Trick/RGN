package fr.vriege.rgn.navigation.coordination;

import fr.vriege.rgn.internal.configuration.NavigationDefaults;
import fr.vriege.rgn.runtime.ExecutionControl;
import fr.vriege.rgn.runtime.RetainedMemoryBudget;
import java.util.Objects;
import java.util.function.Consumer;

/** Native physical CBS work limits. No planning algorithm executes in Java.
 * @param maximumNodes fixed admitted high-level node limit; ignored in automatic mode
 * @param maximumExpansions fixed trajectory comparison/work limit; ignored in automatic mode
 * @param maximumBytes local admitted search storage
 * @param memoryBudget optional shared native admission ledger
 * @param execution native cancellation and deadline shared by preparation and admission
 * @param searchAlgorithm explicit native search family
 * @param maximumObjectiveFactor finite factor at least one; exact requires one
 * @param budgetMode fixed counts or actual growth within time/memory limits
 * @param maximumSeconds automatic preview duration after preparation; fixed ignores it */
public record ReservationCbsConfig(
        long maximumNodes,
        long maximumExpansions,
        long maximumBytes,
        RetainedMemoryBudget memoryBudget,
        ExecutionControl execution,
        ReservationCbsSearchAlgorithm searchAlgorithm,
        double maximumObjectiveFactor,
        ReservationCbsBudgetMode budgetMode,
        double maximumSeconds) {
    /** Preserve the seven-field constructor with fixed budgeting.
     * @param maximumNodes fixed admitted node limit
     * @param maximumExpansions fixed work limit
     * @param maximumBytes admitted local storage
     * @param memoryBudget shared ledger or null
     * @param execution outer execution controls
     * @param searchAlgorithm search family
     * @param maximumObjectiveFactor objective factor */
    public ReservationCbsConfig(
            long maximumNodes,
            long maximumExpansions,
            long maximumBytes,
            RetainedMemoryBudget memoryBudget,
            ExecutionControl execution,
            ReservationCbsSearchAlgorithm searchAlgorithm,
            double maximumObjectiveFactor) {
        this(
                maximumNodes,
                maximumExpansions,
                maximumBytes,
                memoryBudget,
                execution,
                searchAlgorithm,
                maximumObjectiveFactor,
                ReservationCbsBudgetMode.FIXED,
                NavigationDefaults.Runtime.ReservationCbs.MAXIMUM_SECONDS);
    }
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
    /** Validates the selected native resource policy and its limits. */
    public ReservationCbsConfig {
        Objects.requireNonNull(execution);
        Objects.requireNonNull(searchAlgorithm);
        Objects.requireNonNull(budgetMode);
        if (!Double.isFinite(maximumSeconds)
                || maximumSeconds < 0
                || (budgetMode == ReservationCbsBudgetMode.TIME_AND_MEMORY && maximumSeconds == 0))
            throw new IllegalArgumentException("invalid CBS preview duration");
        if (!Double.isFinite(maximumObjectiveFactor)
                || maximumObjectiveFactor < 1.
                || (searchAlgorithm == ReservationCbsSearchAlgorithm.EXACT && maximumObjectiveFactor != 1.))
            throw new IllegalArgumentException("invalid CBS objective factor");
        if (memoryBudget != null && execution.memoryBudget() != null && memoryBudget != execution.memoryBudget())
            throw new IllegalArgumentException("CBS requires a single shared ledger");
        if (maximumNodes < 0
                || maximumExpansions < 0
                || maximumBytes <= 0
                || (budgetMode == ReservationCbsBudgetMode.FIXED && (maximumNodes == 0 || maximumExpansions == 0)))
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
                NavigationDefaults.Runtime.ReservationCbs.MAXIMUM_OBJECTIVE_FACTOR,
                ReservationCbsBudgetMode.fromNative(NavigationDefaults.Runtime.ReservationCbs.BUDGET_MODE),
                NavigationDefaults.Runtime.ReservationCbs.MAXIMUM_SECONDS);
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
