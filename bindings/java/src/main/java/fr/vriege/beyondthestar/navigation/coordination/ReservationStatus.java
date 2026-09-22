package fr.vriege.beyondthestar.navigation.coordination;

/** Native admission result. STALE never means that a passage is free. */
public enum ReservationStatus {
    SUCCESS,
    INVALID_REQUEST,
    CONFLICT,
    STALE,
    BUDGET_EXCEEDED;
    /** Decodes the ABI value. @param value native value @return status */
    public static ReservationStatus fromNative(int value) {
        if (value < 0 || value >= values().length) throw new IllegalArgumentException("unknown reservation status");
        return values()[value];
    }
}
