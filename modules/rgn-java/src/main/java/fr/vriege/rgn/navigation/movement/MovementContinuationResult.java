package fr.vriege.rgn.navigation.movement;

import java.util.List;

/** Complete native proposal or refusal with no member prefix.
 * @param info native status
 * @param steps captured-order outputs, empty on refusal */
public record MovementContinuationResult(MovementContinuationInfo info, List<MovementContinuationStep> steps) {
    /** Copies the complete output list. */
    public MovementContinuationResult {
        steps = List.copyOf(steps);
    }
}
