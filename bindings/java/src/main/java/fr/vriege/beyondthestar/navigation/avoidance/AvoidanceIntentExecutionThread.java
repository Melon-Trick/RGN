package fr.vriege.beyondthestar.navigation.avoidance;

/** Explicit native preparation execution policy; neither option creates a thread. */
public enum AvoidanceIntentExecutionThread {
    /** Execute on the capture owner. */
    OWNER,
    /** Allow a borrowed worker only when all captured oracles support concurrent reads. */
    WORKER
}
