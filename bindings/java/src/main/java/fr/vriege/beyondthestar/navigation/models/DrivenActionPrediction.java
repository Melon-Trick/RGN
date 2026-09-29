package fr.vriege.beyondthestar.navigation.models;

/** Pure action proposal preserving all physical state.
 * @param state proposed full-body state
 * @param complete queue successful acknowledgement for the next observed tick
 * @param interrupted queue a physically stopped interruption; requires a braking request */
public record DrivenActionPrediction(DrivenState state, boolean complete, boolean interrupted) {
    /** Compatibility constructor for an ongoing or successfully completed action.
     * @param state proposed full-body state
     * @param complete queue successful acknowledgement for the next observed tick
     */
    public DrivenActionPrediction(DrivenState state, boolean complete) {
        this(state, complete, false);
    }
    /** Completion and interruption are distinct terminal outcomes. */
    public DrivenActionPrediction {
        if (complete && interrupted)
            throw new IllegalArgumentException("action cannot complete and interrupt together");
    }
    /** Stops the action at the host's explicitly parked full-body state.
     * @param state explicitly held resting body
     * @return a proposal requesting interruption acknowledgement
     */
    public static DrivenActionPrediction interrupted(DrivenState state) {
        return new DrivenActionPrediction(state, false, true);
    }
}
