package fr.vriege.rgn.navigation.coordination.arrival;

/** Native geometric outcome; success neither declares arrival nor publishes motion. */
public enum RestedArrivalStatus {
    /** No pending request member. */
    NOT_REQUESTED,
    /** Every pending member has a contained proposal. */
    SUCCESS,
    /** The entire cohort is not eligible at exact rest inside its original regions. */
    UNAVAILABLE,
    /** An observation or precision is invalid. */
    INVALID_INPUT,
    /** A pending member lacks owner authority to replace its generated endpoint. */
    DENIED,
    /** Explicit participant or scratch admission quota refused. */
    BUDGET_EXCEEDED,
    /** Execution cancelled before publication. */
    CANCELLED,
    /** Execution deadline expired before publication. */
    TIMED_OUT;

    /** Decode the stable zero-based ABI identity.
     * @param value native outcome
     * @return matching outcome
     * @throws IllegalArgumentException if the identity is unknown */
    public static RestedArrivalStatus fromNative(int value) {
        var statuses = values();
        if (value < 0 || value >= statuses.length)
            throw new IllegalArgumentException("unknown rested arrival status " + value);
        return statuses[value];
    }
}
