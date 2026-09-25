package fr.vriege.beyondthestar.navigation.coordination;

import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import java.util.List;
import java.util.Objects;

/** Recovery or scheduling preview outcome. For direct recovery/navigation operations,
 * SUCCESS means the entire group was published. Within ReservedTrafficResult these are
 * private previews: only the outer REPLACED traffic decision confirms publication.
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
