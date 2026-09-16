package fr.vriege.beyondthestar.navigation.avoidance;

import fr.vriege.beyondthestar.geometry.NavigationShape;

/** Mutable callback configuration for {@link ContextAgentConfig}. */
public final class ContextAgentSetup {
    private NavigationShape shape;
    private float maximumSpeed;
    private float maximumAcceleration;
    private float priority;
    private boolean externallyControlled;
    private long group;

    ContextAgentSetup(ContextAgentConfig initial) {
        shape = initial.shape();
        maximumSpeed = initial.maximumSpeed();
        maximumAcceleration = initial.maximumAcceleration();
        priority = initial.priority();
        externallyControlled = initial.externallyControlled();
        group = initial.group();
    }
    /** Sets native collision shape.
     * @param value new value
     * @return this configuration
     */
    public ContextAgentSetup shape(NavigationShape value) {
        shape = value;
        return this;
    }
    /** Sets maximum speed in world units per second.
     * @param value new value
     * @return this configuration
     */
    public ContextAgentSetup maximumSpeed(float value) {
        maximumSpeed = value;
        return this;
    }
    /** Sets acceleration limit in world units per second squared.
     * @param value new value
     * @return this configuration
     */
    public ContextAgentSetup maximumAcceleration(float value) {
        maximumAcceleration = value;
        return this;
    }
    /** Sets positive yielding priority.
     * @param value new value
     * @return this configuration
     */
    public ContextAgentSetup priority(float value) {
        priority = value;
        return this;
    }
    /** Sets whether the host owns integration of this agent.
     * @param value new value
     * @return this configuration
     */
    public ContextAgentSetup externallyControlled(boolean value) {
        externallyControlled = value;
        return this;
    }
    /** Sets application-defined social group identifier.
     * @param value new value
     * @return this configuration
     */
    public ContextAgentSetup group(long value) {
        group = value;
        return this;
    }

    ContextAgentConfig snapshot() {
        return new ContextAgentConfig(shape, maximumSpeed, maximumAcceleration, priority, externallyControlled, group);
    }
}
