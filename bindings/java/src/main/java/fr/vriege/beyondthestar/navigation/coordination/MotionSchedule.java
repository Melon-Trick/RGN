package fr.vriege.beyondthestar.navigation.coordination;

import fr.vriege.beyondthestar.navigation.movement.MovementState;
import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import java.util.List;

/** Native preview, with no live agent or reservation mutation.
 * @param status exact result; failures contain no partial points
 * @param points timed occupancy including goal dwell
 * @param terminal final simulated state, meaningful on success
 * @param steps controller updates used */
public record MotionSchedule(PathResultStatus status, List<TimedPoint> points, MovementState terminal, long steps) {
    /** Retains an immutable schedule. */
    public MotionSchedule {
        points = List.copyOf(points);
    }
}
