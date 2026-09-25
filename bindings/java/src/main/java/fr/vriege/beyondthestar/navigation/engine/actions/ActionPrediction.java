package fr.vriege.beyondthestar.navigation.engine.actions;

import fr.vriege.beyondthestar.navigation.movement.MovementState;
import java.util.Objects;

/** Pure host proposal, including collision and contact policy.
 * @param state predicted observation at the end of this tick
 * @param complete request acknowledgement on the next observed landing tick
 */
public record ActionPrediction(MovementState state, boolean complete) {
    /** Validates the observation. */
    public ActionPrediction {
        Objects.requireNonNull(state, "state");
    }
}
