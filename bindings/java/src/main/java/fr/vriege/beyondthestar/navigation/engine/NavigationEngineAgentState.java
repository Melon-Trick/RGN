package fr.vriege.beyondthestar.navigation.engine;

/** High-level lifecycle state of an engine-owned agent. */
public enum NavigationEngineAgentState {
    /** Unknown or stale agent handle. */
    UNKNOWN,
    /** Agent exists without an active route. */
    IDLE,
    /** A native worker is planning the accepted request. */
    AWAITING_PATH,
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
        return switch (value) {
            case 0 -> UNKNOWN;
            case 1 -> IDLE;
            case 2 -> MOVING;
            case 3 -> TRAVERSING;
            case 4 -> SUCCEEDED;
            case 5 -> FAILED;
            case 6 -> CANCELLED;
            case 7 -> AWAITING_PATH;
            default -> UNKNOWN;
        };
    }
}
