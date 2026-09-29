package fr.vriege.beyondthestar.navigation.world;

/** Native incremental search strategy, sharing retained state with flow fields. */
public enum IncrementalAlgorithm {
    /** Reverse LPA* with a zero heuristic, suitable for shared destinations. */
    REVERSE_LPA,
    /** D* Lite with a moving source and a conservative geometric heuristic. */
    D_STAR_LITE,
    /** Complete parallel relaxation field; topology edits restart its costs. */
    BATCH_BELLMAN_FORD
}
