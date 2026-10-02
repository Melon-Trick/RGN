package fr.vriege.rgn.navigation.query.policy;

/** Built-in distance estimate used by native graph search. */
public enum PathHeuristic {
    /** Straight-line distance. */
    EUCLIDEAN,
    /** Sum of axis-aligned distances. */
    MANHATTAN
}
