package fr.vriege.beyondthestar.navigation.coordination;

import fr.vriege.beyondthestar.navigation.engine.TrafficResult;
import java.util.Objects;

/** Collective traffic decision and both private scheduling previews.
 * Only a REPLACED traffic decision means the candidate group was published.
 * @param traffic aggregate arrival cost and publication decision
 * @param current rescheduled current routes, never published by this operation
 * @param candidate rescheduled alternative routes, published only when replaced
 */
public record ReservedTrafficResult(TrafficResult traffic, ReservationRecovery current, ReservationRecovery candidate) {
    /** Retains immutable results. */
    public ReservedTrafficResult {
        Objects.requireNonNull(traffic);
        Objects.requireNonNull(current);
        Objects.requireNonNull(candidate);
    }
}
