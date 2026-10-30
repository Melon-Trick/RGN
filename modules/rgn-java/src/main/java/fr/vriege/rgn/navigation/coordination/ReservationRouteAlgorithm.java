package fr.vriege.rgn.navigation.coordination;

/** Native candidate-generation family, separate from CBS admission. */
public enum ReservationRouteAlgorithm {
    /** Requery fine routes with bounded exclusions of captured route patches. */
    SPATIAL_EXCLUSION,
    /** Native subset placement for shared fixed-world Ground goals, with user waypoint precision.
     * Unsupported compound/action/moving-frame plans are refused explicitly. */
    ARRIVAL_SUBREGIONS
}
