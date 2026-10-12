package fr.vriege.rgn.navigation.coordination;

import fr.vriege.rgn.internal.configuration.NavigationDefaults;
import fr.vriege.rgn.runtime.ExecutionControl;
import fr.vriege.rgn.runtime.RetainedMemoryBudget;

/** Fluent native CBS admission limits. */
public final class ReservationCbsSetup {
    private long maximumNodes = NavigationDefaults.Runtime.ReservationCbs.MAXIMUM_NODES;
    private long maximumExpansions = NavigationDefaults.Runtime.ReservationCbs.MAXIMUM_EXPANSIONS;
    private long maximumBytes = NavigationDefaults.Runtime.ReservationCbs.MAXIMUM_BYTES;
    private RetainedMemoryBudget memoryBudget;
    private ExecutionControl execution = ExecutionControl.defaults();
    private ReservationCbsSearchAlgorithm searchAlgorithm =
            ReservationCbsSearchAlgorithm.fromNative(NavigationDefaults.Runtime.ReservationCbs.SEARCH_ALGORITHM);
    private double maximumObjectiveFactor = NavigationDefaults.Runtime.ReservationCbs.MAXIMUM_OBJECTIVE_FACTOR;
    private ReservationCbsBudgetMode budgetMode =
            ReservationCbsBudgetMode.fromNative(NavigationDefaults.Runtime.ReservationCbs.BUDGET_MODE);
    private double maximumSeconds = NavigationDefaults.Runtime.ReservationCbs.MAXIMUM_SECONDS;
    /** Choose fixed counts or automatic time/memory admission.
     * @param value native resource policy
     * @return this setup */
    public ReservationCbsSetup budget(ReservationCbsBudgetMode value) {
        budgetMode = value;
        return this;
    }
    /** Bound automatic preview duration after route preparation.
     * @param value finite positive seconds in automatic mode
     * @return this setup */
    public ReservationCbsSetup seconds(double value) {
        maximumSeconds = value;
        return this;
    }
    /** Selects the native search family.
     * @param value explicit family
     * @return this setup */
    public ReservationCbsSetup search(ReservationCbsSearchAlgorithm value) {
        searchAlgorithm = value;
        return this;
    }
    /** Bounds the prepared catalog objective relative to its exact optimum.
     * @param value finite factor at least one; exact requires one
     * @return this setup */
    public ReservationCbsSetup factor(double value) {
        maximumObjectiveFactor = value;
        return this;
    }
    /** Controls native cancellation and deadlines throughout CBS preparation and admission.
     * @param value shared execution control
     * @return this setup */
    public ReservationCbsSetup control(ExecutionControl value) {
        execution = value;
        return this;
    }
    /** Creates the native default limits. */
    public ReservationCbsSetup() {}
    /** Bounds high-level nodes in fixed mode; automatic mode ignores this count.
     * @param value positive fixed limit, or nonnegative ignored automatic count
     * @return this setup */
    public ReservationCbsSetup nodes(long value) {
        maximumNodes = value;
        return this;
    }
    /** Bounds trajectory comparisons and low-level work in fixed mode.
     * @param value positive fixed limit, or nonnegative ignored automatic count
     * @return this setup */
    public ReservationCbsSetup expansions(long value) {
        maximumExpansions = value;
        return this;
    }
    /** Bounds local admitted memory.
     * @param value positive byte limit
     * @return this setup */
    public ReservationCbsSetup bytes(long value) {
        maximumBytes = value;
        return this;
    }
    /** Shares a native ledger with other queries.
     * @param value ledger or null
     * @return this setup */
    public ReservationCbsSetup memory(RetainedMemoryBudget value) {
        memoryBudget = value;
        return this;
    }
    /** Returns validated settings.
     * @return immutable configuration */
    public ReservationCbsConfig settings() {
        return new ReservationCbsConfig(
                maximumNodes,
                maximumExpansions,
                maximumBytes,
                memoryBudget,
                execution,
                searchAlgorithm,
                maximumObjectiveFactor,
                budgetMode,
                maximumSeconds);
    }
}
