package fr.vriege.beyondthestar.navigation.coordination;
/** Fluent coarse-agent specification. Identity, endpoints and speed are required. */
public final class MapfAgentSetup {
    /** Creates an incomplete agent specification. */
    public MapfAgentSetup() {}

    private long id, start, goal;
    private float radius, maximumSpeed;
    /** @param value owner @return this setup */
    public MapfAgentSetup id(long value) {
        id = value;
        return this;
    }
    /** @param value source node @return this setup */
    public MapfAgentSetup start(long value) {
        start = value;
        return this;
    }
    /** @param value destination node @return this setup */
    public MapfAgentSetup goal(long value) {
        goal = value;
        return this;
    }
    /** @param value conservative sphere radius @return this setup */
    public MapfAgentSetup radius(float value) {
        radius = value;
        return this;
    }
    /** @param value maximum linear speed @return this setup */
    public MapfAgentSetup maximumSpeed(float value) {
        maximumSpeed = value;
        return this;
    }
    /** @return immutable agent */
    public MapfAgent settings() {
        return new MapfAgent(id, start, goal, radius, maximumSpeed);
    }
}
