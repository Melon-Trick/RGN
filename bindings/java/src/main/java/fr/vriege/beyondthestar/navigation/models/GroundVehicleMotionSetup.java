package fr.vriege.beyondthestar.navigation.models;

import java.util.List;

/** Callback-local configuration for GroundVehicle dynamics. */
public final class GroundVehicleMotionSetup {
    private float mass;
    private float wheelBase;
    private float trackWidth;
    private float centerOfMassHeight;
    private float wheelRadius;
    private float maximumEngineForce;
    private float maximumBrakeForce;
    private float aerodynamicDrag;
    private float rollingResistance;
    private float maximumSteeringRadians;
    private float finalDriveRatio;
    private float idleEngineSpeed;
    private float redlineEngineSpeed;
    private List<Float> gearRatios;

    GroundVehicleMotionSetup() {
        var value = GroundVehicleMotionConfig.defaults();
        mass = value.mass();
        wheelBase = value.wheelBase();
        trackWidth = value.trackWidth();
        centerOfMassHeight = value.centerOfMassHeight();
        wheelRadius = value.wheelRadius();
        maximumEngineForce = value.maximumEngineForce();
        maximumBrakeForce = value.maximumBrakeForce();
        aerodynamicDrag = value.aerodynamicDrag();
        rollingResistance = value.rollingResistance();
        maximumSteeringRadians = value.maximumSteeringRadians();
        finalDriveRatio = value.finalDriveRatio();
        idleEngineSpeed = value.idleEngineSpeed();
        redlineEngineSpeed = value.redlineEngineSpeed();
        gearRatios = value.gearRatios();
    }
    /** Sets mass.
     * @param value setting
     * @return this setup */
    public GroundVehicleMotionSetup mass(float value) {
        mass = value;
        return this;
    }
    /** Sets wheelBase.
     * @param value setting
     * @return this setup */
    public GroundVehicleMotionSetup wheelBase(float value) {
        wheelBase = value;
        return this;
    }
    /** Sets trackWidth.
     * @param value setting
     * @return this setup */
    public GroundVehicleMotionSetup trackWidth(float value) {
        trackWidth = value;
        return this;
    }
    /** Sets centerOfMassHeight.
     * @param value setting
     * @return this setup */
    public GroundVehicleMotionSetup centerOfMassHeight(float value) {
        centerOfMassHeight = value;
        return this;
    }
    /** Sets wheelRadius.
     * @param value setting
     * @return this setup */
    public GroundVehicleMotionSetup wheelRadius(float value) {
        wheelRadius = value;
        return this;
    }
    /** Sets maximumEngineForce.
     * @param value setting
     * @return this setup */
    public GroundVehicleMotionSetup maximumEngineForce(float value) {
        maximumEngineForce = value;
        return this;
    }
    /** Sets maximumBrakeForce.
     * @param value setting
     * @return this setup */
    public GroundVehicleMotionSetup maximumBrakeForce(float value) {
        maximumBrakeForce = value;
        return this;
    }
    /** Sets aerodynamicDrag.
     * @param value setting
     * @return this setup */
    public GroundVehicleMotionSetup aerodynamicDrag(float value) {
        aerodynamicDrag = value;
        return this;
    }
    /** Sets rollingResistance.
     * @param value setting
     * @return this setup */
    public GroundVehicleMotionSetup rollingResistance(float value) {
        rollingResistance = value;
        return this;
    }
    /** Sets maximumSteeringRadians.
     * @param value setting
     * @return this setup */
    public GroundVehicleMotionSetup maximumSteeringRadians(float value) {
        maximumSteeringRadians = value;
        return this;
    }
    /** Sets finalDriveRatio.
     * @param value setting
     * @return this setup */
    public GroundVehicleMotionSetup finalDriveRatio(float value) {
        finalDriveRatio = value;
        return this;
    }
    /** Sets idleEngineSpeed.
     * @param value setting
     * @return this setup */
    public GroundVehicleMotionSetup idleEngineSpeed(float value) {
        idleEngineSpeed = value;
        return this;
    }
    /** Sets redlineEngineSpeed.
     * @param value setting
     * @return this setup */
    public GroundVehicleMotionSetup redlineEngineSpeed(float value) {
        redlineEngineSpeed = value;
        return this;
    }
    /** Sets gearRatios.
     * @param value setting
     * @return this setup */
    public GroundVehicleMotionSetup gearRatios(List<Float> value) {
        gearRatios = value;
        return this;
    }

    GroundVehicleMotionConfig snapshot() {
        return new GroundVehicleMotionConfig(
                mass,
                wheelBase,
                trackWidth,
                centerOfMassHeight,
                wheelRadius,
                maximumEngineForce,
                maximumBrakeForce,
                aerodynamicDrag,
                rollingResistance,
                maximumSteeringRadians,
                finalDriveRatio,
                idleEngineSpeed,
                redlineEngineSpeed,
                gearRatios);
    }
}
