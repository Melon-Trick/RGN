package fr.vriege.rgn.navigation.coordination.arrival;

import java.util.Map;
import java.util.Objects;

/** Immutable geometric proposals. Owners still certify support/dynamics/separation,
 * validate revisions and install plans atomically before a real controller step.
 * @param status native geometric outcome
 * @param subsets pending input indices mapped to contained subsets; empty on refusal
 * @param peakBytes peak admitted native payload, including preexisting owners;
 *                  Java transport and process RSS are excluded */
public record RestedArrivalResult(RestedArrivalStatus status, Map<Integer, ArrivalSubset> subsets, long peakBytes) {
    /** Copies result values; retains no native handle, control or input callback. */
    public RestedArrivalResult {
        Objects.requireNonNull(status);
        subsets = Map.copyOf(subsets);
    }
}
