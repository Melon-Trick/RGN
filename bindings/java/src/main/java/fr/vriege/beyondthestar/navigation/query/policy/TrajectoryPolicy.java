package fr.vriege.beyondthestar.navigation.query.policy;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;

/**
 * Speed envelope derived from path curvature.
 *
 * @param maximumSpeed upper linear speed in world units per second
 * @param maximumLateralAcceleration upper lateral acceleration in world units per second squared
 */
public record TrajectoryPolicy(float maximumSpeed, float maximumLateralAcceleration) {
    /** Validates finite, positive trajectory limits. */
    public TrajectoryPolicy {
        if (!Float.isFinite(maximumSpeed)
                || maximumSpeed <= 0.0F
                || !Float.isFinite(maximumLateralAcceleration)
                || maximumLateralAcceleration <= 0.0F) {
            throw new IllegalArgumentException("trajectory limits must be finite and positive");
        }
    }

    /**
     * Creates the balanced trajectory policy.
     *
     * @return the generated balanced trajectory policy
     */
    public static TrajectoryPolicy defaults() {
        return new TrajectoryPolicy(
                NavigationDefaults.Pathfinding.Trajectory.MAXIMUM_SPEED,
                NavigationDefaults.Pathfinding.Trajectory.MAXIMUM_LATERAL_ACCELERATION);
    }
}
