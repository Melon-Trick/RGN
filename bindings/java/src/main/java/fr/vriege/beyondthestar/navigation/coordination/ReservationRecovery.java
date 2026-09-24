package fr.vriege.beyondthestar.navigation.coordination;

import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import java.util.List;
import java.util.Objects;

/** Atomic recovery outcome. Only SUCCESS means the entire group was published.
 * Failed outcomes may retain a prefix of diagnostic previews, never published schedules.
 * @param status planning/admission outcome
 * @param conflict reservation admission detail
 * @param failedAgent observation index, or -1 for a group-level result
 * @param schedules previews in observation order */
public record ReservationRecovery(
        PathResultStatus status, ReservationConflict conflict, long failedAgent, List<MotionSchedule> schedules) {
    /** Retains immutable diagnostic snapshots. */
    public ReservationRecovery {
        Objects.requireNonNull(status);
        Objects.requireNonNull(conflict);
        schedules = List.copyOf(schedules);
    }
}
