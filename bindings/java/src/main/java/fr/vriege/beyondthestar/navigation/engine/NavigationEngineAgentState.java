package fr.vriege.beyondthestar.navigation.engine;

/** High-level lifecycle state of an engine-owned agent. */
public enum NavigationEngineAgentState {
    /** Unknown or stale agent handle. */
    UNKNOWN,
    /** Agent exists without an active route. */
    IDLE,
    /** Agent is following an ordinary path segment. */
    MOVING,
    /** Agent is executing a semantic traversal such as a jump or climb. */
    TRAVERSING,
    /** Active request reached its destination. */
    SUCCEEDED,
    /** Active request failed. */
    FAILED,
    /** Active request was cancelled. */
    CANCELLED;

    static NavigationEngineAgentState fromNative(int value) {
        return value >= 0 && value < values().length ? values()[value] : UNKNOWN;
    }
}
