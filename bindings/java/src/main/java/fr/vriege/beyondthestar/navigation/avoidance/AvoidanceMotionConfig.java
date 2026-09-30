package fr.vriege.beyondthestar.navigation.avoidance;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import fr.vriege.beyondthestar.navigation.trajectory.RetainedTrajectoryConstraint;
import java.util.Objects;
import java.util.function.Consumer;

/** Native physical avoidance settings.
 * @param algorithm collision-plane family
 * @param maximumIterations maximum projection sweeps per attempt
 * @param terrain optional retained support oracle
 * @param clearanceRadius extra radius expected by the support oracle
 * @param centerOffset collision centre relative to the movement anchor */
public record AvoidanceMotionConfig(
        AvoidanceMotionAlgorithm algorithm,
        long maximumIterations,
        RetainedTrajectoryConstraint terrain,
        float clearanceRadius,
        Vec3 centerOffset) {
    /** Validates transport values before native admission. */
    public AvoidanceMotionConfig {
        Objects.requireNonNull(algorithm);
        Objects.requireNonNull(centerOffset);
        if (maximumIterations <= 0 || !Float.isFinite(clearanceRadius) || clearanceRadius < 0)
            throw new IllegalArgumentException("invalid physical avoidance settings");
    }
    /** Returns shared native defaults.
     * @return default policy */
    public static AvoidanceMotionConfig defaults() {
        return new AvoidanceMotionConfig(
                AvoidanceMotionAlgorithm.fromNative(NavigationDefaults.Avoidance.Motion.ALGORITHM),
                NavigationDefaults.Avoidance.Motion.MAXIMUM_ITERATIONS,
                null,
                0,
                Vec3.ZERO);
    }
    /** Configures a complete immutable policy.
     * @param configure changes
     * @return configured policy */
    public static AvoidanceMotionConfig configured(Consumer<AvoidanceMotionSetup> configure) {
        var setup = new AvoidanceMotionSetup(defaults());
        Objects.requireNonNull(configure).accept(setup);
        return setup.snapshot();
    }
}
