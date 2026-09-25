package fr.vriege.beyondthestar.navigation.models;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.movement.MovementState;
import fr.vriege.beyondthestar.navigation.movement.MovementSupport;

/** Complete model observation; acceleration is measured from actual host velocities.
 * @param motion motion value
 * @param control control value
 * @param observedAcceleration observedAcceleration value
 * @param support support value
 */
public record DrivenState(
        MotionStep motion, MotionControl control, Vec3 observedAcceleration, MovementSupport support) {
    /** Derives the controller observation from the complete physical state.
     * @return position, observed velocity/acceleration and orientation */
    public MovementState movementState() {
        var state = motion.state();
        return new MovementState(
                state.position(), state.linearVelocity(), observedAcceleration, state.forward(), state.up(), support);
    }
    /** Creates a stationary observation at the origin.
     * @return default state */
    public static DrivenState defaults() {
        return new DrivenState(MotionStep.defaults(), MotionControl.defaults(), Vec3.ZERO, MovementSupport.UNKNOWN);
    }
}
