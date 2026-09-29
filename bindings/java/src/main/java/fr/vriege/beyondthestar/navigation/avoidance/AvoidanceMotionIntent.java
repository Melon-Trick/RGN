package fr.vriege.beyondthestar.navigation.avoidance;

import fr.vriege.beyondthestar.navigation.movement.MovementController;

/** Borrowed continuous controller intent for one atomic native tick.
 * A null controller explicitly denotes stationary occupation and requires zero observed
 * velocity, acceleration and preference. Increment revision after changing controller intent
 * without replacing its immutable plan; ordinary controller progression needs no increment.
 * @param agent participant identity in the target solver
 * @param controller optional continuous controller, borrowed only during the call
 * @param revision host intent revision */
public record AvoidanceMotionIntent(long agent, MovementController controller, long revision) {
    /** Validates the identity. */
    public AvoidanceMotionIntent {
        if (agent <= 0 || revision < 0) throw new IllegalArgumentException("invalid motion intent identity");
    }
}
