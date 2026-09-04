package fr.vriege.beyondthestar.navigation.engine;

/** Native lifecycle of an asynchronous Engine planning request. */
public enum NavigationEngineRequestState {
    /** Invalid or unknown request. */
    INVALID,
    /** Accepted and waiting for a worker. */
    QUEUED,
    /** Currently planning. */
    RUNNING,
    /** Planning completed successfully. */
    SUCCEEDED,
    /** Planning completed without an executable route. */
    FAILED,
    /** Planning was cooperatively cancelled. */
    CANCELLED;

    static NavigationEngineRequestState fromNative(int value) {
        return value >= 0 && value < values().length ? values()[value] : INVALID;
    }
}
