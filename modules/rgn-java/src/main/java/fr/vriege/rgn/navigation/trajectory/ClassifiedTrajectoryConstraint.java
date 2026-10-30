package fr.vriege.rgn.navigation.trajectory;

import fr.vriege.rgn.geometry.Vec3;

/** Optional synchronous typed oracle. Results belong to each call, never shared last-error state.
 * All snapshot, ownership, exception and thread-safety contracts of TrajectoryConstraint apply.
 * Classified and boolean permission must agree for identical inputs and source snapshots.
 */
public interface ClassifiedTrajectoryConstraint extends TrajectoryConstraint {
    /** Certifies or classifies one complete swept segment without publishing movement.
     * @param start segment start
     * @param end segment end
     * @param radius nonnegative finite swept-sphere radius
     * @return non-null per-query result; only REJECTED is a known geometric refusal */
    TrajectorySegmentStatus classifySegment(Vec3 start, Vec3 end, float radius);

    @Override
    default boolean permitsSegment(Vec3 start, Vec3 end, float radius) {
        return classifySegment(start, end, radius) == TrajectorySegmentStatus.PERMITTED;
    }
}
