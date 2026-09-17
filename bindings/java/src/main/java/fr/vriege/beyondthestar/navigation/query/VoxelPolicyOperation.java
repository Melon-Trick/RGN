package fr.vriege.beyondthestar.navigation.query;
/** Stable legacy Volume policy operations; the first three match spatial policy operations. */
public enum VoxelPolicyOperation {
    /** Directed edge admission, exactly zero or one. */
    FILTER,
    /** Base edge cost. */
    TRAVERSAL_COST,
    /** Remaining-cost estimate. */
    HEURISTIC,
    /** Additional multiplier from the legacy filter. */
    COST_MULTIPLIER
}
