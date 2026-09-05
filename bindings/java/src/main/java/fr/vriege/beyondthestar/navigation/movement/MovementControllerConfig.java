package fr.vriege.beyondthestar.navigation.movement;

import fr.vriege.beyondthestar.internal.NavigationDefaults;
import fr.vriege.beyondthestar.navigation.trajectory.MotionPlanConfig;
import java.util.Objects;

/**
 * Spatial tolerances and look-ahead policy for a movement controller.
 *
 * @param waypointTolerance distance at which a discrete waypoint is considered reached
 * @param lookAheadDistance distance ahead of current progress used to select a steering target
 * @param slowdownDistance remaining distance over which arrival braking begins
 * @param minimumProgressDistance cumulative route-distance improvement accepted as progress
 * @param stallTimeoutSeconds duration without accepted progress before reporting a stall
 * @param maximumProgressSampleSeconds largest uninterrupted observation interval; longer host gaps
 *     establish a fresh baseline
 * @param motionPlan policy used by the Engine when building and following its active Ground plan
 */
public record MovementControllerConfig(
        float waypointTolerance,
        float lookAheadDistance,
        float slowdownDistance,
        float minimumProgressDistance,
        float stallTimeoutSeconds,
        float maximumProgressSampleSeconds,
        MotionPlanConfig motionPlan) {
    /**
     * Validates follower distances and progress timing policy.
     *
     * @throws IllegalArgumentException if any value violates the controller contract
     */
    public MovementControllerConfig {
        Objects.requireNonNull(motionPlan, "motionPlan");
        if (!Float.isFinite(waypointTolerance) || waypointTolerance < 0.0F) {
            throw new IllegalArgumentException("waypointTolerance must not be negative");
        }
        if (!Float.isFinite(lookAheadDistance) || lookAheadDistance < waypointTolerance) {
            throw new IllegalArgumentException("lookAheadDistance must cover waypointTolerance");
        }
        if (!Float.isFinite(slowdownDistance) || !(slowdownDistance > 0.0F)) {
            throw new IllegalArgumentException("slowdownDistance must be positive");
        }
        if (!Float.isFinite(minimumProgressDistance) || !(minimumProgressDistance > 0.0F)) {
            throw new IllegalArgumentException("minimumProgressDistance must be positive");
        }
        if (!Float.isFinite(stallTimeoutSeconds) || !(stallTimeoutSeconds > 0.0F)) {
            throw new IllegalArgumentException("stallTimeoutSeconds must be positive");
        }
        if (!Float.isFinite(maximumProgressSampleSeconds) || !(maximumProgressSampleSeconds > 0.0F)) {
            throw new IllegalArgumentException("maximumProgressSampleSeconds must be positive");
        }
    }

    /**
     * Creates a controller with the canonical native motion-plan policy.
     * @param waypointTolerance waypoint arrival distance
     * @param lookAheadDistance steering look-ahead distance
     * @param slowdownDistance arrival braking distance
     * @param minimumProgressDistance accepted cumulative progress
     * @param stallTimeoutSeconds time without progress before a stall
     * @param maximumProgressSampleSeconds largest uninterrupted observation interval
     */
    public MovementControllerConfig(
            float waypointTolerance,
            float lookAheadDistance,
            float slowdownDistance,
            float minimumProgressDistance,
            float stallTimeoutSeconds,
            float maximumProgressSampleSeconds) {
        this(
                waypointTolerance,
                lookAheadDistance,
                slowdownDistance,
                minimumProgressDistance,
                stallTimeoutSeconds,
                maximumProgressSampleSeconds,
                MotionPlanConfig.defaults());
    }

    /**
     * Replaces native motion planning while preserving all follower and progress settings.
     * @param value motion-plan policy
     * @return modified immutable configuration
     */
    public MovementControllerConfig withMotionPlan(MotionPlanConfig value) {
        return new MovementControllerConfig(
                waypointTolerance,
                lookAheadDistance,
                slowdownDistance,
                minimumProgressDistance,
                stallTimeoutSeconds,
                maximumProgressSampleSeconds,
                value);
    }

    /**
     * Creates a controller with the canonical native route-progress policy.
     *
     * @param waypointTolerance distance at which a discrete waypoint is considered reached
     * @param lookAheadDistance distance ahead of current progress used to select a steering target
     * @param slowdownDistance remaining distance over which arrival braking begins
     */
    public MovementControllerConfig(float waypointTolerance, float lookAheadDistance, float slowdownDistance) {
        this(
                waypointTolerance,
                lookAheadDistance,
                slowdownDistance,
                NavigationDefaults.Runtime.Controller.MINIMUM_PROGRESS_DISTANCE,
                NavigationDefaults.Runtime.Controller.STALL_TIMEOUT_SECONDS,
                NavigationDefaults.Runtime.Controller.MAXIMUM_PROGRESS_SAMPLE_SECONDS);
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
                NavigationDefaults.Runtime.Controller.SLOWDOWN_DISTANCE,
                NavigationDefaults.Runtime.Controller.MINIMUM_PROGRESS_DISTANCE,
                NavigationDefaults.Runtime.Controller.STALL_TIMEOUT_SECONDS,
                NavigationDefaults.Runtime.Controller.MAXIMUM_PROGRESS_SAMPLE_SECONDS);
    }
}
