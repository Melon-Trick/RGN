package fr.vriege.beyondthestar.navigation.models;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.movement.MovementSupport;

/** Complete model observation; acceleration is measured from actual host velocities.
 * @param motion motion value
 * @param control control value
 * @param observedAcceleration observedAcceleration value
 * @param support support value
 */
public record DrivenState(
        MotionStep motion, MotionControl control, Vec3 observedAcceleration, MovementSupport support) {
    /** Creates a stationary observation at the origin.
     * @return default state */
    public static DrivenState defaults() {
        return new DrivenState(MotionStep.defaults(), MotionControl.defaults(), Vec3.ZERO, MovementSupport.UNKNOWN);
    }
}
