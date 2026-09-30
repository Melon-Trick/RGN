package fr.vriege.beyondthestar.navigation.coordination;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import fr.vriege.beyondthestar.runtime.ExecutionControl;
import fr.vriege.beyondthestar.runtime.RetainedMemoryBudget;

/** Fluent native CBS admission limits. */
public final class ReservationCbsSetup {
    private long maximumNodes = NavigationDefaults.Runtime.ReservationCbs.MAXIMUM_NODES;
    private long maximumExpansions = NavigationDefaults.Runtime.ReservationCbs.MAXIMUM_EXPANSIONS;
    private long maximumBytes = NavigationDefaults.Runtime.ReservationCbs.MAXIMUM_BYTES;
    private RetainedMemoryBudget memoryBudget;
    private ExecutionControl execution = ExecutionControl.defaults();
    /** Controls native cancellation and deadlines throughout CBS preparation and admission.
     * @param value shared execution control
     * @return this setup */
    public ReservationCbsSetup control(ExecutionControl value) {
        execution = value;
        return this;
    }
    /** Creates the native default limits. */
    public ReservationCbsSetup() {}
    /** Bounds high-level nodes.
     * @param value positive limit
     * @return this setup */
    public ReservationCbsSetup nodes(long value) {
        maximumNodes = value;
        return this;
    }
    /** Bounds trajectory comparisons and low-level work.
     * @param value positive limit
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
        return new ReservationCbsConfig(maximumNodes, maximumExpansions, maximumBytes, memoryBudget, execution);
    }
}
