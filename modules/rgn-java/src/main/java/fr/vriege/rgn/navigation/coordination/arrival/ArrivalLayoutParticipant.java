package fr.vriege.rgn.navigation.coordination.arrival;

import fr.vriege.rgn.geometry.Vec3;
import java.util.Objects;

/** Immutable host origins, body envelope and user arrival/waypoint precision.
 * @param start observed host origin
 * @param goal requested region center
 * @param centerOffset occupied-sphere offset from the host origin
 * @param radius body envelope radius
 * @param up common-plane orientation
 * @param arrivalTolerance original user region radius
 * @param waypointTolerance user execution precision
 */
public record ArrivalLayoutParticipant(
        Vec3 start,
        Vec3 goal,
        Vec3 centerOffset,
        float radius,
        Vec3 up,
        float arrivalTolerance,
        float waypointTolerance) {
    /** Stores the immutable value; numeric admissibility remains native.
     * @param start observed host origin
     * @param goal requested region center
     * @param centerOffset occupied-sphere offset from the host origin
     * @param radius body envelope radius
     * @param up common-plane orientation
     * @param arrivalTolerance original user region radius
     * @param waypointTolerance user execution precision
     */
    public ArrivalLayoutParticipant {
        Objects.requireNonNull(start);
        Objects.requireNonNull(goal);
        Objects.requireNonNull(centerOffset);
        Objects.requireNonNull(up);
    }
}
