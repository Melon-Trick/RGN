package fr.vriege.rgn.navigation.coordination;

/** Native CBS resource admission policy; Java executes no budgeting algorithm. */
public enum ReservationCbsBudgetMode {
    /** Original node and work limits, plus admitted memory and outer controls. */
    FIXED(0),
    /** Actual work grows within preview duration and admitted memory. */
    TIME_AND_MEMORY(1);

    private final int nativeValue;

    ReservationCbsBudgetMode(int nativeValue) {
        this.nativeValue = nativeValue;
    }
    /** Stable ABI identity.
     * @return native identity */
    public int nativeValue() {
        return nativeValue;
    }
    /** Decode a supported native policy.
     * @param value identity
     * @return policy */
    public static ReservationCbsBudgetMode fromNative(int value) {
        for (var mode : values()) if (mode.nativeValue == value) return mode;
        throw new IllegalArgumentException("unknown physical CBS budget mode");
    }
}
