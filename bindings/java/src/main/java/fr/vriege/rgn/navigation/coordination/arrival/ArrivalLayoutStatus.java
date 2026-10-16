package fr.vriege.rgn.navigation.coordination.arrival;

/** Geometry outcome, separate from transport failure or a route/arrival certificate. */
public enum ArrivalLayoutStatus {
    /** A contained geometric subset is available; this is not an execution certificate. */
    SUCCESS(0),
    /** This finite proposal is unavailable without changing the requested region. */
    UNAVAILABLE(1),
    /** An observation, index or geometric control is invalid. */
    INVALID_INPUT(2),
    /** The selected algorithm is not registered; no fallback is selected. */
    UNSUPPORTED_ALGORITHM(3);

    private final int nativeValue;

    ArrivalLayoutStatus(int nativeValue) {
        this.nativeValue = nativeValue;
    }

    /**
     * Identifies this result at the native boundary.
     * @return stable native result identity
     */
    public int nativeValue() {
        return nativeValue;
    }

    /** Decodes the native geometry result.
     * @param value native result identity
     * @return matching result
     * @throws IllegalArgumentException for an unknown ABI identity
     */
    public static ArrivalLayoutStatus fromNative(int value) {
        for (var status : values()) if (status.nativeValue == value) return status;
        throw new IllegalArgumentException("unknown arrival layout status " + value);
    }
}
