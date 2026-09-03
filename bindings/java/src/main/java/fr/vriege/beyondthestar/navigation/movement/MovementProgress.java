package fr.vriege.beyondthestar.navigation.movement;

import java.util.Objects;

/**
 * Immutable native route-progress diagnostic.
 *
 * @param status current native classification
 * @param pathPointIndex latest route point accepted as a progress checkpoint
 * @param secondsWithoutProgress accumulated continuous time below the progress threshold
 * @param referenceRemainingDistance remaining distance at the current checkpoint
 */
public record MovementProgress(
        MovementProgressStatus status,
        long pathPointIndex,
        float secondsWithoutProgress,
        float referenceRemainingDistance) {
    /**
     * Validates an immutable native progress snapshot.
     *
     * @param status current native classification
     * @param pathPointIndex latest accepted route checkpoint
     * @param secondsWithoutProgress accumulated continuous time below the progress threshold
     * @param referenceRemainingDistance remaining distance at the current checkpoint
     */
    public MovementProgress {
        Objects.requireNonNull(status, "status");
        if (pathPointIndex < 0L
                || !Float.isFinite(secondsWithoutProgress)
                || secondsWithoutProgress < 0.0F
                || !Float.isFinite(referenceRemainingDistance)
                || referenceRemainingDistance < 0.0F) {
            throw new IllegalArgumentException("movement progress values must be finite and nonnegative");
        }
    }
}
