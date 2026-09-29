package fr.vriege.beyondthestar.navigation.engine;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.coordination.MotionSchedule;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryConstraintStamp;
import java.util.List;
import java.util.Objects;

/** Captured individual future, including stationary goal hold and per-edge terrain provenance.
 * The caller certifies host action physics and supplies the same observation for both futures.
 * @param schedule complete native or host-certified future
 * @param stamps one provenance per edge, including goal hold
 * @param maximumSpeed converts traffic distance costs to travel seconds
 * @param destination requested destination, independent from arrival tolerance */
public record TrafficForecast(
        MotionSchedule schedule, List<TrajectoryConstraintStamp> stamps, float maximumSpeed, Vec3 destination) {
    /** Captures immutable input; native code validates the schedule and budgets. */
    public TrafficForecast {
        Objects.requireNonNull(schedule);
        Objects.requireNonNull(destination);
        stamps = List.copyOf(stamps);
        if (!Float.isFinite(maximumSpeed) || maximumSpeed <= 0)
            throw new IllegalArgumentException("invalid maximum speed");
    }
}
