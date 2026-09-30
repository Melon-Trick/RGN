package fr.vriege.beyondthestar.navigation.models;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults.Motion.Driver;
import java.util.Objects;
import java.util.function.Consumer;

/** Immutable bounded actuator search settings.
 * @param horizon actuator search setting
 * @param predictionSteps actuator search setting
 * @param sweeps actuator search setting
 * @param orientationWeight actuator search setting
 * @param angularVelocityWeight actuator search setting
 */
public record MotionDriverConfig(
        float horizon, int predictionSteps, int sweeps, double orientationWeight, double angularVelocityWeight) {
    /** Validates bounded work and finite nonnegative weights. */
    public MotionDriverConfig {
        if (!Float.isFinite(horizon)
                || horizon < .01F
                || horizon > 2.F
                || predictionSteps < 1
                || predictionSteps > 16
                || sweeps < 1
                || sweeps > 4
                || !Double.isFinite(orientationWeight)
                || orientationWeight < 0
                || !Double.isFinite(angularVelocityWeight)
                || angularVelocityWeight < 0) throw new IllegalArgumentException("invalid motion driver settings");
    }
    /** Shared native defaults.
     * @return default settings */
    public static MotionDriverConfig defaults() {
        return new MotionDriverConfig(
                Driver.HORIZON,
                Driver.PREDICTION_STEPS,
                Driver.SWEEPS,
                Driver.ORIENTATION_WEIGHT,
                Driver.ANGULAR_VELOCITY_WEIGHT);
    }
    /** Configures an immutable search policy.
     * @param configure callback-local settings
     * @return validated settings */
    public static MotionDriverConfig configure(Consumer<MotionDriverSetup> configure) {
        var setup = new MotionDriverSetup();
        Objects.requireNonNull(configure).accept(setup);
        return setup.snapshot();
    }
}
