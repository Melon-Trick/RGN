package fr.vriege.beyondthestar.navigation.coordination;

import java.util.List;
import java.util.Objects;

/** Result of prioritized fixed-route scheduling; budget exhaustion is not proof of infeasibility.
 * @param conflict admission status and last conflict witness
 * @param delaySeconds attempted departure delay
 * @param attempts checked departure times
 * @param points admitted occupancy schedule, empty on failure */
public record ReservationSchedule(
        ReservationConflict conflict, double delaySeconds, long attempts, List<TimedPoint> points) {
    /** Validates and retains the supplied record components. */
    public ReservationSchedule {
        Objects.requireNonNull(conflict);
        points = List.copyOf(points);
    }
}
