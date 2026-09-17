package fr.vriege.beyondthestar.navigation.models;

import fr.vriege.beyondthestar.geometry.Vec3;

/** Immutable motion values in world distance units, seconds and radians.
 *
 * @param state state value
 *
 * @param linearAcceleration linearAcceleration value
 *
 * @param angularAcceleration angularAcceleration value
 *
 * @param tractionUsage tractionUsage value
 *
 * @param rolloverRisk rolloverRisk value
 *
 * @param stalled stalled value
 */
public record MotionStep(
        MotionState state,
        Vec3 linearAcceleration,
        Vec3 angularAcceleration,
        float tractionUsage,
        float rolloverRisk,
        boolean stalled) {
    /** Native default values.
     * @return default configuration */
    public static MotionStep defaults() {
        return new MotionStep(MotionState.defaults(), Vec3.ZERO, Vec3.ZERO, 0, 0, false);
    }
}
