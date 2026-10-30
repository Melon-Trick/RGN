package fr.vriege.rgn.navigation.coordination.arrival;

import fr.vriege.rgn.navigation.query.PathResultStatus;
import java.util.List;
import java.util.Objects;

/** Transactional geometric result, with no terrain or execution certificate.
 * @param status native preparation outcome
 * @param subsets immutable input-ordered subsets; empty on refusal
 * @param peakBytes peak admitted native scratch, excluding Java transport storage */
public record ArrivalPlacementResult(PathResultStatus status, List<ArrivalSubset> subsets, long peakBytes) {
    /** Copies the result values; no native state or callback is retained. */
    public ArrivalPlacementResult {
        Objects.requireNonNull(status);
        subsets = List.copyOf(subsets);
    }
}
