package fr.vriege.beyondthestar.navigation.query;

/** Lifecycle of an asynchronous native query. */
public enum QueryState {
    /** Scheduler rejected the request before it could run. */
    REJECTED(0),
    /** Request is accepted and waiting for a worker. */
    QUEUED(1),
    /** A worker is actively evaluating the request. */
    RUNNING(2),
    /** Request completed and a path result is available. */
    SUCCEEDED(3),
    /** Request completed with a native search/build failure. */
    FAILED(4),
    /** Cooperative cancellation ended the request. */
    CANCELLED(5),
    /** A configured queue or execution deadline ended the request. */
    TIMED_OUT(6),
    /** Forward-compatible representation of a state added by a newer ABI minor. */
    UNKNOWN(-1);

    private final int nativeValue;

    QueryState(int nativeValue) {
        this.nativeValue = nativeValue;
    }

    /**
     * Maps a stable ABI state and preserves unknown values for forward compatibility.
     *
     * @param value native ABI state value
     * @return the matching state, or {@link #UNKNOWN}
     */
    public static QueryState fromNative(int value) {
        for (QueryState state : values()) {
            if (state.nativeValue == value) {
                return state;
            }
        }
        return UNKNOWN;
    }
}
