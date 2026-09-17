package fr.vriege.beyondthestar.navigation.models;

import fr.vriege.beyondthestar.geometry.Vec3;

/** Immutable motion values in world distance units, seconds and radians.
 *
 * @param position position value
 *
 * @param forward forward value
 *
 * @param up up value
 *
 * @param linearVelocity linearVelocity value
 *
 * @param angularVelocity angularVelocity value
 *
 * @param engineSpeedRadians engineSpeedRadians value
 *
 * @param gear gear value
 */
public record MotionState(
        Vec3 position,
        Vec3 forward,
        Vec3 up,
        Vec3 linearVelocity,
        Vec3 angularVelocity,
        float engineSpeedRadians,
        int gear) {
    /** Native default values.
     * @return default configuration */
    public static MotionState defaults() {
        return new MotionState(Vec3.ZERO, new Vec3(1, 0, 0), new Vec3(0, 0, 1), Vec3.ZERO, Vec3.ZERO, 0, 0);
    }
}
