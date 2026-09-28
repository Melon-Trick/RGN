package fr.vriege.beyondthestar.navigation.models;

import java.util.function.Consumer;

/** Callback-local physical execution configuration. */
public final class DrivenSetup {
    private MotionDriverConfig driver = MotionDriverConfig.defaults();
    private MotionEnvironment environment = MotionEnvironment.defaults();
    private boolean parkingEnabled = DrivenConfig.defaults().parkingEnabled();
    private float parkingSpeed = DrivenConfig.defaults().parkingSpeed();
    private float parkingAngularSpeed = DrivenConfig.defaults().parkingAngularSpeed();

    private DrivenActionPredictor actionPrediction;

    DrivenSetup() {}
    /** Configures pure full-body action physics.
     * @param value predictor, or null to disable actions
     * @return this setup */
    public DrivenSetup actions(DrivenActionPredictor value) {
        actionPrediction = value;
        return this;
    }
    /** Applies the configured physical execution policy.
     * @param value actuator policy
     * @return this setup */
    public DrivenSetup driver(MotionDriverConfig value) {
        driver = value;
        return this;
    }
    /** Applies the configured physical execution policy.
     * @param configure actuator settings
     * @return this setup */
    public DrivenSetup driver(Consumer<MotionDriverSetup> configure) {
        return driver(MotionDriverConfig.configure(configure));
    }
    /** Applies the configured physical execution policy.
     * @param value forces and medium
     * @return this setup */
    public DrivenSetup environment(MotionEnvironment value) {
        environment = value;
        return this;
    }
    /** Applies the configured physical execution policy.
     * @param value explicit host holding capability
     * @return this setup */
    public DrivenSetup parkingEnabled(boolean value) {
        parkingEnabled = value;
        return this;
    }
    /** Returns the configured value.
     * @return this setup with host holding enabled */
    public DrivenSetup parking() {
        return parkingEnabled(true);
    }
    /** Applies the configured physical execution policy.
     * @param value linear speed threshold
     * @return this setup */
    public DrivenSetup parkingSpeed(float value) {
        parkingSpeed = value;
        return this;
    }
    /** Applies the configured physical execution policy.
     * @param value angular speed threshold
     * @return this setup */
    public DrivenSetup parkingAngularSpeed(float value) {
        parkingAngularSpeed = value;
        return this;
    }

    DrivenConfig value() {
        return new DrivenConfig(
                driver, environment, parkingEnabled, parkingSpeed, parkingAngularSpeed, actionPrediction);
    }
}
