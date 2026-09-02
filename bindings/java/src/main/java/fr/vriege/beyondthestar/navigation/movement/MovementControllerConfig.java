package fr.vriege.beyondthestar.navigation.movement;

import fr.vriege.beyondthestar.internal.NavigationDefaults;

/**
 * Spatial tolerances and look-ahead policy for a movement controller.
 *
 * @param waypointTolerance distance at which a discrete waypoint is considered reached
 * @param lookAheadDistance distance ahead of current progress used to select a steering target
 * @param slowdownDistance remaining distance over which arrival braking begins
 */
public record MovementControllerConfig(float waypointTolerance, float lookAheadDistance, float slowdownDistance) {
    /**
     * Validates nonnegative follower distances.
     *
     * @throws IllegalArgumentException if a distance is negative
     */
    public MovementControllerConfig {
        if (!Float.isFinite(waypointTolerance)
                || !Float.isFinite(lookAheadDistance)
                || !Float.isFinite(slowdownDistance)
                || waypointTolerance < 0.0F
                || lookAheadDistance < 0.0F
                || slowdownDistance < 0.0F) {
            throw new IllegalArgumentException("controller distances cannot be negative");
        }
    }

    /**
     * Returns general-purpose follower defaults.
     *
     * @return 0.25 waypoint tolerance and two-world-unit look-ahead/slowdown distances
     */
    public static MovementControllerConfig defaults() {
        return new MovementControllerConfig(
                NavigationDefaults.Runtime.Controller.WAYPOINT_TOLERANCE,
                NavigationDefaults.Runtime.Controller.LOOK_AHEAD_DISTANCE,
                NavigationDefaults.Runtime.Controller.SLOWDOWN_DISTANCE);
    }
}
