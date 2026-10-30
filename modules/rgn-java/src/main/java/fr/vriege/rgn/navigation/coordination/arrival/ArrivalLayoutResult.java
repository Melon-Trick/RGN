package fr.vriege.rgn.navigation.coordination.arrival;

import java.util.Objects;
import java.util.Optional;

/** Native geometric result only; no route, collision or eventual-arrival guarantee.
 * @param status native geometry outcome
 * @param subset available execution subset, otherwise empty
 */
public record ArrivalLayoutResult(ArrivalLayoutStatus status, Optional<ArrivalSubset> subset) {
    /** Stores the immutable value; numeric admissibility remains native.
     * @param status native geometry outcome
     * @param subset available execution subset, otherwise empty
     */
    public ArrivalLayoutResult {
        Objects.requireNonNull(status);
        Objects.requireNonNull(subset);
    }
}
