package fr.vriege.beyondthestar.navigation.movement;

import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import java.util.List;

/** One indivisible native group proposal. Apply every returned state and use nextPoint for the
 * next pure step. Failure returns empty lists; no cursor or actor is partially advanced.
 * @param status native path status
 * @param failure precise group failure
 * @param nextPoint common next timeline index
 * @param seconds common timestamp
 * @param completed all members reached the physical endpoint
 * @param states certified next states
 * @param commands corresponding native commands */
public record MovingFormationStep(
        PathResultStatus status,
        MovingFormationFailure failure,
        long nextPoint,
        double seconds,
        boolean completed,
        List<MovementState> states,
        List<MovementCommand> commands) {
    /** Retains independent immutable output lists. */
    public MovingFormationStep {
        states = List.copyOf(states);
        commands = List.copyOf(commands);
    }
}
