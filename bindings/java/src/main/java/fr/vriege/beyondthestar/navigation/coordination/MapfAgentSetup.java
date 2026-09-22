package fr.vriege.beyondthestar.navigation.coordination;
/** Fluent coarse-agent specification. Identity, endpoints and speed are required. */
public final class MapfAgentSetup {
    /** Creates an incomplete agent specification. */
    public MapfAgentSetup() {}

    private long id, start, goal;
    private float radius, maximumSpeed;
    /**
     * Sets the nonzero, caller-owned identity.
     *
     * @param value owner
     * @return this setup
     */
    public MapfAgentSetup id(long value) {
        id = value;
        return this;
    }
    /**
     * Sets the source node identity in the captured graph.
     *
     * @param value source node
     *
     * @return this setup
     */
    public MapfAgentSetup start(long value) {
        start = value;
        return this;
    }
    /**
     * Sets the destination node identity in the captured graph.
     *
     * @param value destination node
     *
     * @return this setup
     */
    public MapfAgentSetup goal(long value) {
        goal = value;
        return this;
    }
    /**
     * Sets the spherical body radius in world units.
     *
     * @param value conservative sphere radius
     * @return this setup
     */
    public MapfAgentSetup radius(float value) {
        radius = value;
        return this;
    }
    /**
     * Sets the positive speed used by default travel-time costs.
     *
     * @param value maximum linear speed
     * @return this setup
     */
    public MapfAgentSetup maximumSpeed(float value) {
        maximumSpeed = value;
        return this;
    }
    /**
     * Returns validated immutable settings.
     *
     * @return immutable agent
     */
    public MapfAgent settings() {
        return new MapfAgent(id, start, goal, radius, maximumSpeed);
    }
}
