package fr.vriege.beyondthestar.navigation;

/**
 * Native global-search algorithms exposed by ABI 1.2.
 *
 * <p>A* stays on graph edges; Theta* variants introduce line-of-sight shortcuts; kinematic A*
 * expands heading/pitch constrained states. Algorithm choice affects both path character and query
 * cost, so production code should benchmark representative terrain and agent profiles.</p>
 */
public enum SearchAlgorithm {
    /** Conventional optimal graph search for the configured cost and heuristic. */
    A_STAR,
    /** Any-angle search that tests parents for direct visibility while expanding. */
    THETA_STAR,
    /** Lazy any-angle search that defers some visibility validation for lower average cost. */
    LAZY_THETA_STAR,
    /** State-lattice search honoring turn, pitch, direction and reverse constraints. */
    KINEMATIC_A_STAR,
    /** Uniform-cost graph search without a heuristic or hierarchy restriction. */
    DIJKSTRA
}
