package fr.vriege.beyondthestar.navigation.query;
/** Native repair escalation, distinct from query success/failure. */
public enum ReplanLevel {
    /** Existing suffix remains usable without a search. */
    LOCAL_AVOIDANCE,
    /** A searched prefix rejoins a validated suffix. */
    PARTIAL_REPLAN,
    /** Complete search replaces the route. */
    FULL_REPLAN,
    /** No usable route was produced. */
    FAILED
}
