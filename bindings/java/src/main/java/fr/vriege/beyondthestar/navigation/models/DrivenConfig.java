package fr.vriege.beyondthestar.navigation.models;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults.Motion.Driven;
import java.util.Objects;
import java.util.function.Consumer;

/** Physical execution policy. Parking is an explicit host promise to hold a settled pose.
 * @param driver actuator fitting
 * @param environment forces and medium
 * @param parkingEnabled host parking capability
 * @param parkingSpeed linear settling threshold
 * @param parkingAngularSpeed angular settling threshold
 * @param actionPrediction pure full-body action predictor, or null
 */
public record DrivenConfig(
        MotionDriverConfig driver,
        MotionEnvironment environment,
        boolean parkingEnabled,
        float parkingSpeed,
        float parkingAngularSpeed,
        DrivenActionPredictor actionPrediction) {
    /** Retains the continuous-only configuration constructor.
     * @param driver actuator fitting
     * @param environment forces and medium
     * @param parkingEnabled explicit holding capability
     * @param parkingSpeed linear settling threshold
     * @param parkingAngularSpeed angular settling threshold */
    public DrivenConfig(
            MotionDriverConfig driver,
            MotionEnvironment environment,
            boolean parkingEnabled,
            float parkingSpeed,
            float parkingAngularSpeed) {
        this(driver, environment, parkingEnabled, parkingSpeed, parkingAngularSpeed, null);
    }
    /** Validates parking thresholds and required configuration values. */
    public DrivenConfig {
        Objects.requireNonNull(driver);
        Objects.requireNonNull(environment);
        if (!Float.isFinite(parkingSpeed)
                || parkingSpeed < 0
                || !Float.isFinite(parkingAngularSpeed)
                || parkingAngularSpeed < 0) throw new IllegalArgumentException("invalid parking thresholds");
    }
    /** Returns the configured value.
     * @return native defaults */
    public static DrivenConfig defaults() {
        return new DrivenConfig(
                MotionDriverConfig.defaults(),
                MotionEnvironment.defaults(),
                Driven.PARKING_ENABLED,
                Driven.PARKING_SPEED,
                Driven.PARKING_ANGULAR_SPEED);
    }
    /** Applies the configured physical execution policy.
     * @param configure callback-local settings
     * @return immutable policy */
    public static DrivenConfig configure(Consumer<DrivenSetup> configure) {
        var setup = new DrivenSetup();
        Objects.requireNonNull(configure).accept(setup);
        return setup.value();
    }
}
