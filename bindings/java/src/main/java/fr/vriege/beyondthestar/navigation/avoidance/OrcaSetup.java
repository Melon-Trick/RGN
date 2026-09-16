package fr.vriege.beyondthestar.navigation.avoidance;

/** Mutable callback configuration for {@link OrcaConfig}. */
public final class OrcaSetup {
    private float timeStep;
    private float neighbourDistance;
    private long maximumNeighbours;
    private float timeHorizon;
    private float defaultRadius;
    private float defaultMaximumSpeed;

    OrcaSetup(OrcaConfig initial) {
        timeStep = initial.timeStep();
        neighbourDistance = initial.neighbourDistance();
        maximumNeighbours = initial.maximumNeighbours();
        timeHorizon = initial.timeHorizon();
        defaultRadius = initial.defaultRadius();
        defaultMaximumSpeed = initial.defaultMaximumSpeed();
    }
    /** Sets simulation step in seconds, positive.
     * @param value new value
     * @return this configuration
     */
    public OrcaSetup timeStep(float value) {
        timeStep = value;
        return this;
    }
    /** Sets neighbour search radius in world units.
     * @param value new value
     * @return this configuration
     */
    public OrcaSetup neighbourDistance(float value) {
        neighbourDistance = value;
        return this;
    }
    /** Sets positive bound on considered neighbours.
     * @param value new value
     * @return this configuration
     */
    public OrcaSetup maximumNeighbours(long value) {
        maximumNeighbours = value;
        return this;
    }
    /** Sets prediction horizon in seconds, positive.
     * @param value new value
     * @return this configuration
     */
    public OrcaSetup timeHorizon(float value) {
        timeHorizon = value;
        return this;
    }
    /** Sets default sphere radius in world units.
     * @param value new value
     * @return this configuration
     */
    public OrcaSetup defaultRadius(float value) {
        defaultRadius = value;
        return this;
    }
    /** Sets default speed in world units per second.
     * @param value new value
     * @return this configuration
     */
    public OrcaSetup defaultMaximumSpeed(float value) {
        defaultMaximumSpeed = value;
        return this;
    }

    OrcaConfig snapshot() {
        return new OrcaConfig(
                timeStep, neighbourDistance, maximumNeighbours, timeHorizon, defaultRadius, defaultMaximumSpeed);
    }
}
