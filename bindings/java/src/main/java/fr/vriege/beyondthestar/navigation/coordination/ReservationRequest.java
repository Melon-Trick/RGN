package fr.vriege.beyondthestar.navigation.coordination;

import java.util.List;

/** Immutable member of an atomic reservation group.
 * @param agent stable nonzero identity
 * @param radius conservative spherical radius
 * @param points complete timed occupancy, including waits and goal dwell
 */
public record ReservationRequest(long agent, float radius, List<TimedPoint> points) {
    /** Copies the schedule; semantic validity is checked by the native reservation table. */
    public ReservationRequest {
        points = List.copyOf(points);
    }
}
