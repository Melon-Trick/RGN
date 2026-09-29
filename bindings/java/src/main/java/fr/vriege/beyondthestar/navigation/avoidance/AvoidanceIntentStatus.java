package fr.vriege.beyondthestar.navigation.avoidance;

/** Native forecast outcome, distinct from the actually published composition. */
public enum AvoidanceIntentStatus {
    /** Reactive selection needed no forecast. */
    NOT_REQUESTED(0),
    /** Complete forecast or retained forecast was certified. */
    SUCCESS(1),
    /** Malformed or inconsistent input. */
    INVALID_INPUT(2),
    /** A participant lacks the supported continuous capability. */
    UNSUPPORTED_CAPABILITY(3),
    /** An observed terrain stamp changed. */
    STALE(4),
    /** Physical or support forecast failed. */
    FORECAST_REJECTED(5),
    /** Complete common-horizon occupations conflict. */
    CONFLICT(6),
    /** A shared work or allocation bound was exhausted. */
    BUDGET_EXHAUSTED(7),
    /** Cancellation or deadline interrupted the transaction. */
    INTERRUPTED(8),
    /** The actual collective first-step certificate refused. */
    PHYSICAL_REJECTED(9);
    private final int value;

    AvoidanceIntentStatus(int value) {
        this.value = value;
    }
    /** Decodes the native identity.
     * @param value native identity
     * @return matching outcome */
    public static AvoidanceIntentStatus fromNative(int value) {
        for (var result : values()) if (result.value == value) return result;
        throw new IllegalArgumentException("unknown native intent outcome");
    }
}
