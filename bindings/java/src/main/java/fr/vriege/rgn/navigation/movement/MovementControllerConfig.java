package fr.vriege.rgn.navigation.movement;

import fr.vriege.rgn.internal.configuration.NavigationDefaults;
import fr.vriege.rgn.navigation.trajectory.MotionPlanConfig;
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
 * @param maximumPredictionSteps bounded physical forecast steps; zero disables anticipation
 * @param motionPlan policy used by the Engine when building and following its active Ground plan
 * @param arrivalTolerance explicit final destination radius; zero uses waypointTolerance
 * @param predictionMode ordinary physical prefix; retained in snapshots and prepared controllers
 */
public record MovementControllerConfig(
        float waypointTolerance,
        float lookAheadDistance,
        float slowdownDistance,
        float minimumProgressDistance,
        float stallTimeoutSeconds,
        float maximumProgressSampleSeconds,
        MotionPlanConfig motionPlan,
        long maximumPredictionSteps,
        float arrivalTolerance,
        MovementPredictionMode predictionMode) {
    /**
     * Validates follower distances and progress timing policy.
     *
     * @throws IllegalArgumentException if any value violates the controller contract
     */
    public MovementControllerConfig {
        Objects.requireNonNull(motionPlan, "motionPlan");
        Objects.requireNonNull(predictionMode, "predictionMode");
        if (!Float.isFinite(arrivalTolerance) || arrivalTolerance < 0) {
            throw new IllegalArgumentException("arrivalTolerance must be finite and nonnegative");
        }
        if (maximumPredictionSteps < 0) {
            throw new IllegalArgumentException("maximumPredictionSteps must not be negative");
        }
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

    /** Preserves the canonical prediction policy for the legacy nine-argument form.
     * @param waypointTolerance intermediate tolerance
     * @param lookAheadDistance steering look-ahead
     * @param slowdownDistance approach distance
     * @param minimumProgressDistance accepted route progress
     * @param stallTimeoutSeconds stall timeout
     * @param maximumProgressSampleSeconds observation gap
     * @param motionPlan fitting policy
     * @param maximumPredictionSteps finite prefix budget
     * @param arrivalTolerance final tolerance
     */
    public MovementControllerConfig(
            float waypointTolerance,
            float lookAheadDistance,
            float slowdownDistance,
            float minimumProgressDistance,
            float stallTimeoutSeconds,
            float maximumProgressSampleSeconds,
            MotionPlanConfig motionPlan,
            long maximumPredictionSteps,
            float arrivalTolerance) {
        this(
                waypointTolerance,
                lookAheadDistance,
                slowdownDistance,
                minimumProgressDistance,
                stallTimeoutSeconds,
                maximumProgressSampleSeconds,
                motionPlan,
                maximumPredictionSteps,
                arrivalTolerance,
                MovementPredictionMode.fromNative(NavigationDefaults.Runtime.Controller.PREDICTION_MODE));
    }

    /** Selects the native ordinary-prefix policy; does not change any numeric limit.
     * @param value supported policy
     * @return configured immutable settings
     */
    public MovementControllerConfig predictionMode(MovementPredictionMode value) {
        return new MovementControllerConfig(
                waypointTolerance,
                lookAheadDistance,
                slowdownDistance,
                minimumProgressDistance,
                stallTimeoutSeconds,
                maximumProgressSampleSeconds,
                motionPlan,
                maximumPredictionSteps,
                arrivalTolerance,
                value);
    }

    /**
     * Preserves the legacy arrival policy.
     * @param waypointTolerance intermediate and final waypoint tolerance
     * @param lookAheadDistance steering distance
     * @param slowdownDistance braking distance
     * @param minimumProgressDistance progress threshold
     * @param stallTimeoutSeconds stall observation time
     * @param maximumProgressSampleSeconds observation gap limit
     * @param motionPlan motion planning policy
     * @param maximumPredictionSteps forecast budget
     */
    public MovementControllerConfig(
            float waypointTolerance,
            float lookAheadDistance,
            float slowdownDistance,
            float minimumProgressDistance,
            float stallTimeoutSeconds,
            float maximumProgressSampleSeconds,
            MotionPlanConfig motionPlan,
            long maximumPredictionSteps) {
        this(
                waypointTolerance,
                lookAheadDistance,
                slowdownDistance,
                minimumProgressDistance,
                stallTimeoutSeconds,
                maximumProgressSampleSeconds,
                motionPlan,
                maximumPredictionSteps,
                NavigationDefaults.Runtime.Controller.ARRIVAL_TOLERANCE);
    }

    /**
     * Sets the final arrival region without changing intermediate tracking or action endpoints.
     * @param value radius; zero restores the waypoint tolerance
     * @return configured immutable policy
     */
    public MovementControllerConfig arrivalRadius(float value) {
        return new MovementControllerConfig(
                waypointTolerance,
                lookAheadDistance,
                slowdownDistance,
                minimumProgressDistance,
                stallTimeoutSeconds,
                maximumProgressSampleSeconds,
                motionPlan,
                maximumPredictionSteps,
                value,
                predictionMode);
    }

    /**
     * Creates a controller with the default physical forecast budget.
     * @param waypointTolerance arrival tolerance
     * @param lookAheadDistance steering distance
     * @param slowdownDistance arrival braking distance
     * @param minimumProgressDistance progress threshold
     * @param stallTimeoutSeconds stall observation time
     * @param maximumProgressSampleSeconds observation gap limit
     * @param motionPlan motion planning policy
     */
    public MovementControllerConfig(
            float waypointTolerance,
            float lookAheadDistance,
            float slowdownDistance,
            float minimumProgressDistance,
            float stallTimeoutSeconds,
            float maximumProgressSampleSeconds,
            MotionPlanConfig motionPlan) {
        this(
                waypointTolerance,
                lookAheadDistance,
                slowdownDistance,
                minimumProgressDistance,
                stallTimeoutSeconds,
                maximumProgressSampleSeconds,
                motionPlan,
                NavigationDefaults.Runtime.Controller.MAXIMUM_PREDICTION_STEPS);
    }

    /**
     * Sets the physical forecast work budget, preserving other controller settings.
     * @param value maximum predicted steps; zero disables
     * @return configured immutable policy
     */
    public MovementControllerConfig predictionSteps(long value) {
        return new MovementControllerConfig(
                waypointTolerance,
                lookAheadDistance,
                slowdownDistance,
                minimumProgressDistance,
                stallTimeoutSeconds,
                maximumProgressSampleSeconds,
                motionPlan,
                value,
                arrivalTolerance,
                predictionMode);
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
                value,
                maximumPredictionSteps,
                arrivalTolerance,
                predictionMode);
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
     * @return defaults from the shared navigation configuration schema
     */
    public static MovementControllerConfig defaults() {
        return new MovementControllerConfig(
                NavigationDefaults.Runtime.Controller.WAYPOINT_TOLERANCE,
                NavigationDefaults.Runtime.Controller.LOOK_AHEAD_DISTANCE,
                NavigationDefaults.Runtime.Controller.SLOWDOWN_DISTANCE,
                NavigationDefaults.Runtime.Controller.MINIMUM_PROGRESS_DISTANCE,
                NavigationDefaults.Runtime.Controller.STALL_TIMEOUT_SECONDS,
                NavigationDefaults.Runtime.Controller.MAXIMUM_PROGRESS_SAMPLE_SECONDS,
                MotionPlanConfig.defaults(),
                NavigationDefaults.Runtime.Controller.MAXIMUM_PREDICTION_STEPS,
                NavigationDefaults.Runtime.Controller.ARRIVAL_TOLERANCE);
    }
}
