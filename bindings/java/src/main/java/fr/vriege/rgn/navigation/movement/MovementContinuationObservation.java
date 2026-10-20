package fr.vriege.rgn.navigation.movement;

import java.util.Objects;

/** Fresh full-state observation. Order may differ from capture.
 * @param identity reservation owner
 * @param revision unchanged host intention revision
 * @param state exact previously authorized state */
public record MovementContinuationObservation(long identity, long revision, MovementState state) {
    /** Retains the complete observation. */
    public MovementContinuationObservation {
        Objects.requireNonNull(state);
    }
}
