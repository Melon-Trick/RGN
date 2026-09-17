package fr.vriege.beyondthestar.navigation.models;

/** Stateless, thread-safe host dynamics. Native validation checks the complete result.
 * This callback does not replace collision/contact handling by the host world. */
@FunctionalInterface
public interface MotionStrategy {
    /** Integrates one step.
     *
     * @param state current state
     *
     * @param control normalized actuator controls
     *
     * @param environment forces and medium
     *
     * @param deltaTime positive finite seconds
     *
     * @return complete valid step; throwing rejects the step
     */
    MotionStep step(MotionState state, MotionControl control, MotionEnvironment environment, float deltaTime);
}
