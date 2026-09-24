package fr.vriege.beyondthestar.navigation.engine;
/** Outcome of a native optional route reconsideration. */
public enum TrafficDecision {
    /** No eligible check has run yet. */
    DEFERRED,
    /** The existing route offers insufficient savings to replace. */
    RETAINED,
    /** A physically forecast candidate was published. */
    REPLACED,
    /** Reserved, action or observation-only route needs another execution contract. */
    UNSUPPORTED,
    /** Candidate refusal; the live route is preserved. */
    FAILED;
    /** Converts a native identity with strict validation.
     * @param value native identity
     * @return decision */
    public static TrafficDecision fromNative(int value) {
        if (value < 0 || value >= values().length) throw new IllegalArgumentException("unknown traffic decision");
        return values()[value];
    }
}
