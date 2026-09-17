package fr.vriege.beyondthestar.navigation.models;

import fr.vriege.beyondthestar.geometry.Vec3;

/** Callback-local configuration for SixDof dynamics. */
public final class SixDofMotionSetup {
    private float mass;
    private Vec3 inertia;
    private float maximumThrust;
    private float maximumLift;
    private float wingArea;
    private float liftCoefficient;
    private float dragCoefficient;
    private Vec3 maximumControlTorque;
    private float stallSpeed;
    private float gravityScale;

    SixDofMotionSetup() {
        var value = SixDofMotionConfig.defaults();
        mass = value.mass();
        inertia = value.inertia();
        maximumThrust = value.maximumThrust();
        maximumLift = value.maximumLift();
        wingArea = value.wingArea();
        liftCoefficient = value.liftCoefficient();
        dragCoefficient = value.dragCoefficient();
        maximumControlTorque = value.maximumControlTorque();
        stallSpeed = value.stallSpeed();
        gravityScale = value.gravityScale();
    }
    /** Sets mass.
     * @param value setting
     * @return this setup */
    public SixDofMotionSetup mass(float value) {
        mass = value;
        return this;
    }
    /** Sets inertia.
     * @param value setting
     * @return this setup */
    public SixDofMotionSetup inertia(Vec3 value) {
        inertia = value;
        return this;
    }
    /** Sets maximumThrust.
     * @param value setting
     * @return this setup */
    public SixDofMotionSetup maximumThrust(float value) {
        maximumThrust = value;
        return this;
    }
    /** Sets maximumLift.
     * @param value setting
     * @return this setup */
    public SixDofMotionSetup maximumLift(float value) {
        maximumLift = value;
        return this;
    }
    /** Sets wingArea.
     * @param value setting
     * @return this setup */
    public SixDofMotionSetup wingArea(float value) {
        wingArea = value;
        return this;
    }
    /** Sets liftCoefficient.
     * @param value setting
     * @return this setup */
    public SixDofMotionSetup liftCoefficient(float value) {
        liftCoefficient = value;
        return this;
    }
    /** Sets dragCoefficient.
     * @param value setting
     * @return this setup */
    public SixDofMotionSetup dragCoefficient(float value) {
        dragCoefficient = value;
        return this;
    }
    /** Sets maximumControlTorque.
     * @param value setting
     * @return this setup */
    public SixDofMotionSetup maximumControlTorque(Vec3 value) {
        maximumControlTorque = value;
        return this;
    }
    /** Sets stallSpeed.
     * @param value setting
     * @return this setup */
    public SixDofMotionSetup stallSpeed(float value) {
        stallSpeed = value;
        return this;
    }
    /** Sets gravityScale.
     * @param value setting
     * @return this setup */
    public SixDofMotionSetup gravityScale(float value) {
        gravityScale = value;
        return this;
    }

    SixDofMotionConfig snapshot() {
        return new SixDofMotionConfig(
                mass,
                inertia,
                maximumThrust,
                maximumLift,
                wingArea,
                liftCoefficient,
                dragCoefficient,
                maximumControlTorque,
                stallSpeed,
                gravityScale);
    }
}
