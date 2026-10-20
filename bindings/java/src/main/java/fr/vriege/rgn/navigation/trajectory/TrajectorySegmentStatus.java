package fr.vriege.rgn.navigation.trajectory;

/** Per-query native swept-segment provenance; only REJECTED identifies a geometric refusal. */
public enum TrajectorySegmentStatus {
    /** Entire swept segment was certified. */
    PERMITTED(0),
    /** A completed geometric query refused certification. */
    REJECTED(1),
    /** Invalid source or query inputs. */
    INVALID_REQUEST(2),
    /** Work or memory admission was exhausted; do not try another policy. */
    BUDGET_EXCEEDED(3),
    /** The captured source changed. */
    STALE_SOURCE(4),
    /** Cooperative cancellation. */
    CANCELLED(5),
    /** Absolute execution deadline expired. */
    TIMED_OUT(6),
    /** Legacy boolean refusal or an unclassified numerical limit; no retry permission. */
    UNCLASSIFIED_REFUSAL(7);

    private final int value;
    // K dense ABI identities: O(K) references initialized once, O(1) decode,
    // no per-query values() array clone. Class loading and exception allocation
    // remain separate; this is transport, not a Java certification algorithm.
    private static final TrajectorySegmentStatus[] NATIVE_VALUES = values();

    TrajectorySegmentStatus(int value) {
        this.value = value;
    }
    /** Returns the stable C identity.
     * @return native identity */
    public int nativeValue() {
        return value;
    }
    /** Decodes a known identity without converting unknown refusals to collisions.
     * @param value native identity
     * @return classified result */
    public static TrajectorySegmentStatus fromNative(int value) {
        if (value < 0 || value >= NATIVE_VALUES.length)
            throw new IllegalArgumentException("unknown trajectory segment status");
        return NATIVE_VALUES[value];
    }
}
