package fr.vriege.rgn.navigation.coordination;

/** Native physical CBS search families. Java performs no search. */
public enum ReservationCbsSearchAlgorithm {
    /** Minimizes the prepared finite catalog objective. */
    EXACT(0),
    /** Guides eligible nodes by arrival cost under an explicit objective factor. */
    BOUNDED_ARRIVAL(1); // Native identity 2 is retired and must never be reused.

    private final int nativeValue;

    ReservationCbsSearchAlgorithm(int nativeValue) {
        this.nativeValue = nativeValue;
    }
    /** Stable C ABI identity.
     * @return native search identity */
    public int nativeValue() {
        return nativeValue;
    }
    /** Decodes a supported family.
     * @param value native identity
     * @return matching family */
    public static ReservationCbsSearchAlgorithm fromNative(int value) {
        for (var item : values()) if (item.nativeValue == value) return item;
        throw new IllegalArgumentException("unknown physical CBS search algorithm");
    }
}
