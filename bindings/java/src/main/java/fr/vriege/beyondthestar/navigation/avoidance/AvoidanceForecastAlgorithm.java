package fr.vriege.beyondthestar.navigation.avoidance;

/** Native terminal forecast strategy; both modes certify exact rest and collective occupancy. */
public enum AvoidanceForecastAlgorithm {
    /** Follow each requested route through exact terminal rest. */
    DESTINATION(0),
    /** Certify collective braking, then admit safe requested steps with braking tails. */
    STOPPING(1);
    private final int value;

    AvoidanceForecastAlgorithm(int value) {
        this.value = value;
    }
    /** Returns the C identity.
     * @return stable native identity */
    public int nativeValue() {
        return value;
    }
    /** Decodes a supported family.
     * @param value native identity
     * @return matching family */
    public static AvoidanceForecastAlgorithm fromNative(int value) {
        for (var item : values()) if (item.value == value) return item;
        throw new IllegalArgumentException("unknown physical avoidance algorithm");
    }
}
