package fr.vriege.beyondthestar.navigation.avoidance;

import java.util.Objects;

/** Native snapshot admission, without running a forecast or publishing movement.
 * @param work owned preparation, or null on refusal; close it on its capture thread
 * @param result capture diagnostic */
public record AvoidanceIntentCapture(PreparedAvoidanceIntents work, AvoidanceIntentResult result) {
    /** Requires an explicit diagnostic even when capture is refused. */
    public AvoidanceIntentCapture {
        Objects.requireNonNull(result);
    }
}
