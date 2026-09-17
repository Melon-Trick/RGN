package fr.vriege.beyondthestar.navigation.providers;

/** Outcome of a host provider query, sharing the plugin status protocol. */
public enum ProviderStatus {
    /** Complete route. */
    SUCCESS,
    /** Reachable prefix. */
    PARTIAL,
    /** No route. */
    NO_PATH,
    /** Invalid or unsupported request. */
    INVALID_REQUEST,
    /** Work budget exhausted. */
    BUDGET_EXCEEDED,
    /** Cooperative cancellation. */
    CANCELLED,
    /** Deadline expired. */
    TIMED_OUT
}
