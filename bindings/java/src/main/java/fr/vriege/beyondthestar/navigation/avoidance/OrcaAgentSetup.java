package fr.vriege.beyondthestar.navigation.avoidance;

import fr.vriege.beyondthestar.geometry.NavigationShape;
import fr.vriege.beyondthestar.geometry.Vec3;

/** Mutable callback configuration for {@link OrcaAgentConfig}. */
public final class OrcaAgentSetup {
    private NavigationShape shape;
    private float neighbourDistance;
    private float timeHorizon;
    private float maximumSpeed;
    private Vec3 velocity;
    private Vec3 velocityPlaneNormal;
    private long maximumNeighbours;

    OrcaAgentSetup(OrcaAgentConfig initial) {
        shape = initial.shape();
        neighbourDistance = initial.neighbourDistance();
        timeHorizon = initial.timeHorizon();
        maximumSpeed = initial.maximumSpeed();
        velocity = initial.velocity();
        velocityPlaneNormal = initial.velocityPlaneNormal();
        maximumNeighbours = initial.maximumNeighbours();
    }
    /** Sets native collision shape.
     * @param value new value
     * @return this configuration
     */
    public OrcaAgentSetup shape(NavigationShape value) {
        shape = value;
        return this;
    }
    /** Sets neighbour search radius in world units.
     * @param value new value
     * @return this configuration
     */
    public OrcaAgentSetup neighbourDistance(float value) {
        neighbourDistance = value;
        return this;
    }
    /** Sets prediction horizon in seconds, positive.
     * @param value new value
     * @return this configuration
     */
    public OrcaAgentSetup timeHorizon(float value) {
        timeHorizon = value;
        return this;
    }
    /** Sets maximum speed in world units per second.
     * @param value new value
     * @return this configuration
     */
    public OrcaAgentSetup maximumSpeed(float value) {
        maximumSpeed = value;
        return this;
    }
    /** Sets initial observed velocity.
     * @param value new value
     * @return this configuration
     */
    public OrcaAgentSetup velocity(Vec3 value) {
        velocity = value;
        return this;
    }
    /** Sets positive bound on considered neighbours.
     * @param value new value
     * @return this configuration
     */
    public OrcaAgentSetup maximumNeighbours(long value) {
        maximumNeighbours = value;
        return this;
    }

    /** Restricts avoidance to a plane while preserving requested motion along its normal.
     * @param value plane normal, or zero for unrestricted 3D avoidance
     * @return this configuration
     */
    public OrcaAgentSetup velocityPlaneNormal(Vec3 value) {
        velocityPlaneNormal = value;
        return this;
    }

    OrcaAgentConfig snapshot() {
        return new OrcaAgentConfig(
                shape, neighbourDistance, timeHorizon, maximumSpeed, velocity, maximumNeighbours, velocityPlaneNormal);
    }
}
