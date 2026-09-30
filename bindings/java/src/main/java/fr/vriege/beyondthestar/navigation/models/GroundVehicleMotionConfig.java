package fr.vriege.beyondthestar.navigation.models;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults.Motion.GroundVehicle;
import java.util.List;

/** Immutable motion values in world distance units, seconds and radians.
 *
 * @param mass mass value
 *
 * @param wheelBase wheelBase value
 *
 * @param trackWidth trackWidth value
 *
 * @param centerOfMassHeight centerOfMassHeight value
 *
 * @param wheelRadius wheelRadius value
 *
 * @param maximumEngineForce maximumEngineForce value
 *
 * @param maximumBrakeForce maximumBrakeForce value
 *
 * @param aerodynamicDrag aerodynamicDrag value
 *
 * @param rollingResistance rollingResistance value
 *
 * @param maximumSteeringRadians maximumSteeringRadians value
 *
 * @param finalDriveRatio finalDriveRatio value
 *
 * @param idleEngineSpeed idleEngineSpeed value
 *
 * @param redlineEngineSpeed redlineEngineSpeed value
 *
 * @param gearRatios gearRatios value
 */
public record GroundVehicleMotionConfig(
        float mass,
        float wheelBase,
        float trackWidth,
        float centerOfMassHeight,
        float wheelRadius,
        float maximumEngineForce,
        float maximumBrakeForce,
        float aerodynamicDrag,
        float rollingResistance,
        float maximumSteeringRadians,
        float finalDriveRatio,
        float idleEngineSpeed,
        float redlineEngineSpeed,
        List<Float> gearRatios) {
    /** Copies the gear list to keep the model configuration immutable. */
    public GroundVehicleMotionConfig {
        gearRatios = List.copyOf(gearRatios);
    }
    /** Native default values.
     * @return default configuration */
    public static GroundVehicleMotionConfig defaults() {
        return new GroundVehicleMotionConfig(
                GroundVehicle.MASS,
                GroundVehicle.WHEEL_BASE,
                GroundVehicle.TRACK_WIDTH,
                GroundVehicle.CENTER_OF_MASS_HEIGHT,
                GroundVehicle.WHEEL_RADIUS,
                GroundVehicle.MAXIMUM_ENGINE_FORCE,
                GroundVehicle.MAXIMUM_BRAKE_FORCE,
                GroundVehicle.AERODYNAMIC_DRAG,
                GroundVehicle.ROLLING_RESISTANCE,
                GroundVehicle.MAXIMUM_STEERING_RADIANS,
                GroundVehicle.FINAL_DRIVE_RATIO,
                GroundVehicle.IDLE_ENGINE_SPEED,
                GroundVehicle.REDLINE_ENGINE_SPEED,
                List.of(
                        GroundVehicle.GEAR_RATIO1,
                        GroundVehicle.GEAR_RATIO2,
                        GroundVehicle.GEAR_RATIO3,
                        GroundVehicle.GEAR_RATIO4,
                        GroundVehicle.GEAR_RATIO5,
                        GroundVehicle.GEAR_RATIO6));
    }
}
