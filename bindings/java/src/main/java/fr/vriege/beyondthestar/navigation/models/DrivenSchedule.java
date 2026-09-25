package fr.vriege.beyondthestar.navigation.models;

import fr.vriege.beyondthestar.navigation.coordination.TimedPoint;
import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import java.util.List;

/** Isolated physical rollout, including an explicit stationary goal hold.
 * @param status status value
 * @param points points value
 * @param terminal terminal value
 * @param steps steps value
 * @param modelSteps modelSteps value
 */
public record DrivenSchedule(
        PathResultStatus status, List<TimedPoint> points, DrivenState terminal, long steps, long modelSteps) {
    /** Retains an immutable copy of the scheduled points. */
    public DrivenSchedule {
        points = List.copyOf(points);
    }
}
