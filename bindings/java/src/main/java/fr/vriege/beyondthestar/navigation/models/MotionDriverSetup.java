package fr.vriege.beyondthestar.navigation.models;

/** Callback-local actuator search configuration. */
public final class MotionDriverSetup {
    private float horizon;
    private int predictionSteps;
    private int sweeps;
    private double orientationWeight;
    private double angularVelocityWeight;

    MotionDriverSetup() {
        var value = MotionDriverConfig.defaults();
        horizon = value.horizon();
        predictionSteps = value.predictionSteps();
        sweeps = value.sweeps();
        orientationWeight = value.orientationWeight();
        angularVelocityWeight = value.angularVelocityWeight();
    }
    /** Sets horizon.
     * @param value setting
     * @return this setup */
    public MotionDriverSetup horizon(float value) {
        horizon = value;
        return this;
    }
    /** Sets predictionSteps.
     * @param value setting
     * @return this setup */
    public MotionDriverSetup predictionSteps(int value) {
        predictionSteps = value;
        return this;
    }
    /** Sets sweeps.
     * @param value setting
     * @return this setup */
    public MotionDriverSetup sweeps(int value) {
        sweeps = value;
        return this;
    }
    /** Sets orientationWeight.
     * @param value setting
     * @return this setup */
    public MotionDriverSetup orientationWeight(double value) {
        orientationWeight = value;
        return this;
    }
    /** Sets angularVelocityWeight.
     * @param value setting
     * @return this setup */
    public MotionDriverSetup angularVelocityWeight(double value) {
        angularVelocityWeight = value;
        return this;
    }

    MotionDriverConfig snapshot() {
        return new MotionDriverConfig(horizon, predictionSteps, sweeps, orientationWeight, angularVelocityWeight);
    }
}
