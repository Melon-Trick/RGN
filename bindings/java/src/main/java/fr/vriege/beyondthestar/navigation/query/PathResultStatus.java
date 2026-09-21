package fr.vriege.beyondthestar.navigation.query;

/** Exact native search outcome, independent of ABI transport errors. */
public enum PathResultStatus {
    /** Complete route. */
    SUCCESS,
    /** Reachable prefix. */
    PARTIAL,
    /** No route exists under the requested policy. */
    NO_PATH,
    /** Invalid or unsupported request. */
    INVALID_REQUEST,
    /** Work admission exhausted. */
    BUDGET_EXCEEDED,
    /** Required volume generation is no longer available. */
    STALE_VOLUME,
    /** Cooperative cancellation. */
    CANCELLED,
    /** Deadline expired. */
    TIMED_OUT
}
