package fr.vriege.beyondthestar.navigation.trajectory;

import fr.vriege.beyondthestar.geometry.Vec3;

/**
 * Borrowed collision snapshot used by native certification, not a Java pathfinding implementation.
 * Methods run synchronously on the calling thread. Reject unknown space and certify the entire
 * swept sphere, not just endpoints or samples. Do not change the trajectory after certification.
 * Synchronous guided-link calls borrow this object. Provider captures and retainConstraint retain it;
 * those uses require immutable thread-safe snapshots. Future world edits require engine invalidation.
 */
public interface TrajectoryConstraint {
    /** Reads the identity of the collision snapshot and its policy.
     * @return identity of the collision data and policy; changes invalidate in-flight validation
     */
    TrajectoryConstraintStamp stamp();

    /** Checks whether a point is covered by the supplied snapshot.
     * @param point world-space point
     * @return whether the point is covered by this collision snapshot
     */
    boolean contains(Vec3 point);

    /** Certifies the complete swept sphere without sampling gaps.
     * @param start segment start
     * @param end segment end
     * @param radius nonnegative sphere radius
     * @return whether the entire swept sphere, including endpoints, is collision-free
     */
    boolean permitsSegment(Vec3 start, Vec3 end, float radius);
}
