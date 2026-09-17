package fr.vriege.beyondthestar.navigation.models;

/** Immutable motion values in world distance units, seconds and radians.
 *
 * @param throttle throttle value
 *
 * @param brake brake value
 *
 * @param steering steering value
 *
 * @param pitch pitch value
 *
 * @param yaw yaw value
 *
 * @param roll roll value
 *
 * @param lift lift value
 */
public record MotionControl(
        float throttle, float brake, float steering, float pitch, float yaw, float roll, float lift) {
    /** Native default values.
     * @return default configuration */
    public static MotionControl defaults() {
        return new MotionControl(0, 0, 0, 0, 0, 0, 0);
    }
}
