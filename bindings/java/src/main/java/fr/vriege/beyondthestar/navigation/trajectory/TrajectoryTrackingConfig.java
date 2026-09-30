package fr.vriege.beyondthestar.navigation.trajectory;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import java.util.Objects;
import java.util.function.Consumer;

/** Native discrete projection and target hysteresis settings.
 *
 * @param maximumDeviation native maximumDeviation
 *
 * @param targetMovementThreshold native targetMovementThreshold
 *
 * @param projectionSpacing native projectionSpacing
 *
 * @param maximumProjectionSamples native maximumProjectionSamples
 */
public record TrajectoryTrackingConfig(
        float maximumDeviation, float targetMovementThreshold, float projectionSpacing, long maximumProjectionSamples) {
    /** Checks the native finite/nonnegative limits and positive sampling quota. */
    public TrajectoryTrackingConfig {
        if (!Float.isFinite(maximumDeviation)
                || maximumDeviation < 0
                || !Float.isFinite(targetMovementThreshold)
                || targetMovementThreshold < 0
                || !Float.isFinite(projectionSpacing)
                || projectionSpacing <= 0
                || maximumProjectionSamples <= 0) throw new IllegalArgumentException("invalid tracking limits");
    }
    /** Native defaults.
     * @return immutable settings */
    public static TrajectoryTrackingConfig defaults() {
        return new TrajectoryTrackingConfig(
                NavigationDefaults.Trajectory.Tracking.MAXIMUM_DEVIATION,
                NavigationDefaults.Trajectory.Tracking.TARGET_MOVEMENT_THRESHOLD,
                NavigationDefaults.Trajectory.Tracking.PROJECTION_SPACING,
                NavigationDefaults.Trajectory.Tracking.MAXIMUM_PROJECTION_SAMPLES);
    }
    /** Configures a tracker policy.
     * @param configure synchronous setup
     * @return immutable settings */
    public static TrajectoryTrackingConfig configure(Consumer<TrajectoryTrackingSetup> configure) {
        var setup = new TrajectoryTrackingSetup();
        Objects.requireNonNull(configure).accept(setup);
        return setup.settings();
    }
}
