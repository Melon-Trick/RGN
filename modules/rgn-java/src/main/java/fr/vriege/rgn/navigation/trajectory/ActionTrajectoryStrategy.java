package fr.vriege.rgn.navigation.trajectory;

import fr.vriege.rgn.navigation.movement.MovementState;

/** Pure continuous action curve. Must be thread-safe, independent of live bodies and deterministic
 * for the same time. Sampling does not acknowledge or start an action. */
@FunctionalInterface
public interface ActionTrajectoryStrategy {
    /** Evaluates a complete state within the declared duration.
     * @param seconds time within the trajectory
     * @return position and derivatives; landing/contact must not be invented */
    MovementState sample(float seconds);
}
