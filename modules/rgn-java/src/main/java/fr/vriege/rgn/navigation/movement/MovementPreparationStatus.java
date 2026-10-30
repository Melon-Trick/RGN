package fr.vriege.rgn.navigation.movement;

/** Exact native preparation outcome; no fallback is hidden behind these identities. */
public enum MovementPreparationStatus {
    /** A controller and its complete finite forecast were retained. */
    SUCCESS(0),
    /** All authorized completed trials refused an executable continuation. */
    NO_PATH(1),
    /** Invalid source or request. */
    INVALID_REQUEST(2),
    /** Cumulative work or memory admission exhausted. */
    BUDGET_EXCEEDED(3),
    /** Retained support became stale. */
    STALE_SOURCE(4),
    /** Cooperative cancellation. */
    CANCELLED(5),
    /** Whole-call deadline expired. */
    TIMED_OUT(6),
    /** No supported continuous retained plan. */
    UNSUPPORTED_PLAN(7),
    /** An unknown refusal forbids authorizing another mode. */
    UNCLASSIFIED_REFUSAL(8);

    private final int value;

    MovementPreparationStatus(int value) {
        this.value = value;
    }
    /** Stable C result identity.
     * @return identity */
    public int nativeValue() {
        return value;
    }
    /** Decode a known protocol result.
     * @param value native identity
     * @return exact outcome */
    public static MovementPreparationStatus fromNative(int value) {
        for (var status : values()) if (status.value == value) return status;
        throw new IllegalArgumentException("unknown movement preparation status");
    }
}
