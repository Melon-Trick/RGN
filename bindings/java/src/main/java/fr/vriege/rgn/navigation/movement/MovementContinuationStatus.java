package fr.vriege.rgn.navigation.movement;

/** Result identities for exact native group execution; no scheduling policy. */
public enum MovementContinuationStatus {
    /** Captured successfully; no movement has been authorized yet. */
    READY(0),
    /** A complete frame was committed. */
    SUCCESS(1),
    /** Invalid descriptor or retryable malformed observations. */
    INVALID_REQUEST(2),
    /** The source model or exact clock cannot satisfy the contract. */
    UNSUPPORTED_CAPABILITY(3),
    /** Observation, intention, table clock/generation or support is stale. */
    STALE(4),
    /** A retained cancellation grant has been revoked. */
    CANCELLED(5),
    /** The retained absolute deadline has elapsed. */
    TIMED_OUT(6),
    /** Owner admission or the frame counter capacity was exhausted. */
    BUDGET_EXCEEDED(7),
    /** A physical command or reserved interval was refused. */
    REJECTED(8),
    /** Explicitly revoked, or revoked after a foreign exception. */
    REVOKED(9);

    private final int value;

    MovementContinuationStatus(int value) {
        this.value = value;
    }
    /** Returns the ABI identity.
     * @return stable native identity */
    public int nativeValue() {
        return value;
    }
    /** Decodes a native result.
     * @param value native identity
     * @return matching result */
    public static MovementContinuationStatus fromNative(int value) {
        for (var status : values()) if (status.value == value) return status;
        throw new IllegalArgumentException("unknown continuation status: " + value);
    }
}
