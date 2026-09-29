package fr.vriege.beyondthestar.runtime;

/** Shared native cancellation, deadline and retained-allocation admission.
 * @param memoryBudget optional shared ledger
 * @param cancellation optional monotonic cancellation token
 * @param maximumSeconds positive per-call duration, or zero for no deadline */
public record ExecutionControl(
        RetainedMemoryBudget memoryBudget, CancellationToken cancellation, double maximumSeconds) {
    /** Validates the duration before entering native code. */
    public ExecutionControl {
        if (!Double.isFinite(maximumSeconds) || maximumSeconds < 0)
            throw new IllegalArgumentException("invalid execution duration");
    }
    /** Unrestricted execution control.
     * @return empty control */
    public static ExecutionControl defaults() {
        return new ExecutionControl(null, null, 0);
    }
    /** Uses a shared allocation ledger.
     * @param value optional ledger
     * @return immutable updated control */
    public ExecutionControl memory(RetainedMemoryBudget value) {
        return new ExecutionControl(value, cancellation, maximumSeconds);
    }
    /** Uses a monotonic cancellation token.
     * @param value optional token
     * @return immutable updated control */
    public ExecutionControl cancellation(CancellationToken value) {
        return new ExecutionControl(memoryBudget, value, maximumSeconds);
    }
    /** Bounds one native call by a relative deadline.
     * @param seconds duration, zero disables deadline
     * @return immutable updated control */
    public ExecutionControl timeout(double seconds) {
        return new ExecutionControl(memoryBudget, cancellation, seconds);
    }
}
