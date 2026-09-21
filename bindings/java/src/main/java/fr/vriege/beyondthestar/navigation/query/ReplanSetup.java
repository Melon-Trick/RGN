package fr.vriege.beyondthestar.navigation.query;
/** Callback-local fluent repair policy. */
public final class ReplanSetup {
    private long maximumValidatedSegments;
    private long maximumRepairCandidates;
    private boolean enablePartialReplan;
    /** Creates the shared default policy. */
    public ReplanSetup() {
        var defaults = ReplanConfig.defaults();
        maximumValidatedSegments = defaults.maximumValidatedSegments();
        maximumRepairCandidates = defaults.maximumRepairCandidates();
        enablePartialReplan = defaults.enablePartialReplan();
    }
    /** Sets suffix work admission.
     * @param value positive segment count
     * @return this setup */
    public ReplanSetup maximumValidatedSegments(long value) {
        maximumValidatedSegments = value;
        return this;
    }
    /** Sets partial repair work admission.
     * @param value positive candidate count
     * @return this setup */
    public ReplanSetup maximumRepairCandidates(long value) {
        maximumRepairCandidates = value;
        return this;
    }
    /** Enables partial repair attempts.
     * @param value enabled
     * @return this setup */
    public ReplanSetup enablePartialReplan(boolean value) {
        enablePartialReplan = value;
        return this;
    }
    /** Captures validated settings.
     * @return immutable configuration */
    public ReplanConfig settings() {
        return new ReplanConfig(maximumValidatedSegments, maximumRepairCandidates, enablePartialReplan);
    }
}
