package fr.vriege.beyondthestar.navigation.coordination;

import fr.vriege.beyondthestar.geometry.Vec3;

/**
 * Fluent input without a terminal build method.
 */
public final class FormationAgentSetup {
    private long id = 0;
    private Vec3 position = Vec3.ZERO;
    private float radius = 0;
    private float maximumSpeed = 0;
    private long previousSlot = 0;
    /**
     * Creates editable settings.
     */
    public FormationAgentSetup() {}
    /**
     * Sets the nonzero, caller-owned identity.
     *
     * @param value id
     * @return this setup
     */
    public FormationAgentSetup id(long value) {
        id = value;
        return this;
    }
    /**
     * Sets the world-space position.
     *
     * @param value position
     * @return this setup
     */
    public FormationAgentSetup position(Vec3 value) {
        position = value;
        return this;
    }
    /**
     * Sets the spherical body radius in world units.
     *
     * @param value radius
     * @return this setup
     */
    public FormationAgentSetup radius(float value) {
        radius = value;
        return this;
    }
    /**
     * Sets the positive speed used by default travel-time costs.
     *
     * @param value maximumSpeed
     * @return this setup
     */
    public FormationAgentSetup maximumSpeed(float value) {
        maximumSpeed = value;
        return this;
    }
    /**
     * Sets the previous target identity, or zero for no preference.
     *
     * @param value previousSlot
     * @return this setup
     */
    public FormationAgentSetup previousSlot(long value) {
        previousSlot = value;
        return this;
    }

    FormationAgent settings() {
        return new FormationAgent(id, position, radius, maximumSpeed, previousSlot);
    }
}
