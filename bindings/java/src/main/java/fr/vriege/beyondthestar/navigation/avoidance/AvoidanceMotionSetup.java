package fr.vriege.beyondthestar.navigation.avoidance;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.trajectory.RetainedTrajectoryConstraint;

/** Fluent native physical avoidance policy. */
public final class AvoidanceMotionSetup {
    private AvoidanceMotionAlgorithm algorithm;
    private long maximumIterations;
    private RetainedTrajectoryConstraint terrain;
    private float clearanceRadius;
    private Vec3 centerOffset;

    AvoidanceMotionSetup(AvoidanceMotionConfig value) {
        algorithm = value.algorithm();
        maximumIterations = value.maximumIterations();
        terrain = value.terrain();
        clearanceRadius = value.clearanceRadius();
        centerOffset = value.centerOffset();
    }
    /** Selects the plane family.
     * @param value family
     * @return this setup */
    public AvoidanceMotionSetup strategy(AvoidanceMotionAlgorithm value) {
        algorithm = value;
        return this;
    }
    /** Bounds projection work.
     * @param value positive sweep count
     * @return this setup */
    public AvoidanceMotionSetup iterations(long value) {
        maximumIterations = value;
        return this;
    }
    /** Sets retained support.
     * @param value optional support
     * @param radius oracle radius
     * @return this setup */
    public AvoidanceMotionSetup support(RetainedTrajectoryConstraint value, float radius) {
        terrain = value;
        clearanceRadius = radius;
        return this;
    }
    /** Sets the collision-centre displacement.
     * @param value fixed world offset
     * @return this setup */
    public AvoidanceMotionSetup offset(Vec3 value) {
        centerOffset = value;
        return this;
    }

    AvoidanceMotionConfig snapshot() {
        return new AvoidanceMotionConfig(algorithm, maximumIterations, terrain, clearanceRadius, centerOffset);
    }
}
