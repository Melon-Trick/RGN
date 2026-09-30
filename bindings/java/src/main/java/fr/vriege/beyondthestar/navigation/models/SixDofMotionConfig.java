package fr.vriege.beyondthestar.navigation.models;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults.Motion.SixDof;

/** Immutable motion values in world distance units, seconds and radians.
 *
 * @param mass mass value
 *
 * @param inertia inertia value
 *
 * @param maximumThrust maximumThrust value
 *
 * @param maximumLift maximumLift value
 *
 * @param wingArea wingArea value
 *
 * @param liftCoefficient liftCoefficient value
 *
 * @param dragCoefficient dragCoefficient value
 *
 * @param maximumControlTorque maximumControlTorque value
 *
 * @param stallSpeed stallSpeed value
 *
 * @param gravityScale gravityScale value
 */
public record SixDofMotionConfig(
        float mass,
        Vec3 inertia,
        float maximumThrust,
        float maximumLift,
        float wingArea,
        float liftCoefficient,
        float dragCoefficient,
        Vec3 maximumControlTorque,
        float stallSpeed,
        float gravityScale) {
    /** Native default values.
     * @return default configuration */
    public static SixDofMotionConfig defaults() {
        return new SixDofMotionConfig(
                SixDof.MASS,
                new Vec3(SixDof.INERTIA_X, SixDof.INERTIA_Y, SixDof.INERTIA_Z),
                SixDof.MAXIMUM_THRUST,
                SixDof.MAXIMUM_LIFT,
                SixDof.WING_AREA,
                SixDof.LIFT_COEFFICIENT,
                SixDof.DRAG_COEFFICIENT,
                new Vec3(
                        SixDof.MAXIMUM_CONTROL_TORQUE_X,
                        SixDof.MAXIMUM_CONTROL_TORQUE_Y,
                        SixDof.MAXIMUM_CONTROL_TORQUE_Z),
                SixDof.STALL_SPEED,
                SixDof.GRAVITY_SCALE);
    }
}
