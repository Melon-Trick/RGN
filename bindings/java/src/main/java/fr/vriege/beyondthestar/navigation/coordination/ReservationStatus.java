package fr.vriege.beyondthestar.navigation.coordination;

/** Native admission result. STALE never means that a passage is free. */
public enum ReservationStatus {
    /** Admission succeeded. */
    SUCCESS,
    /** The request violates the input contract. */
    INVALID_REQUEST,
    /** The trajectory conflicts with retained occupancy. */
    CONFLICT,
    /** The table generation no longer matches the requested world. */
    STALE,
    /** Admission exceeded configured resource limits. */
    BUDGET_EXCEEDED;
    /**
     * Decodes the ABI value.
     * @param value native value
     * @return status
     */
    public static ReservationStatus fromNative(int value) {
        if (value < 0 || value >= values().length) throw new IllegalArgumentException("unknown reservation status");
        return values()[value];
    }
}
