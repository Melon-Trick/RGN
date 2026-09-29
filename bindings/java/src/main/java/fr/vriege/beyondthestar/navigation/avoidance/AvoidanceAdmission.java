package fr.vriege.beyondthestar.navigation.avoidance;

/** Actually published native composition. */
public enum AvoidanceAdmission {
    /** No state was published. */
    NONE(0),
    /** The certified reactive candidate was published. */
    REACTIVE(1),
    /** A newly certified complete forecast admitted the first step. */
    FORECAST(2),
    /** A matching retained forecast admitted the next step. */
    RETAINED_FORECAST(3);
    private final int value;

    AvoidanceAdmission(int value) {
        this.value = value;
    }
    /** Decodes the native identity.
     * @param value native identity
     * @return matching outcome */
    public static AvoidanceAdmission fromNative(int value) {
        for (var result : values()) if (result.value == value) return result;
        throw new IllegalArgumentException("unknown native intent outcome");
    }
}
