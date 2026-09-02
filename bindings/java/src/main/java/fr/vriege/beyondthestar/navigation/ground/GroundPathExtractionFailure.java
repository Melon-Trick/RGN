package fr.vriege.beyondthestar.navigation.ground;

/** Exact operation that prevented a polygon corridor from becoming an executable path. */
public enum GroundPathExtractionFailure {
    /** No extraction failure occurred. */
    NONE,
    /** Detour straight-path extraction returned an error. */
    STRAIGHT_PATH_QUERY,
    /** Detour returned a partial straight path. */
    STRAIGHT_PATH_PARTIAL,
    /** Straight-path extraction exhausted its point budget. */
    STRAIGHT_PATH_POINT_BUDGET,
    /** The extracted straight path contained no point. */
    EMPTY_STRAIGHT_PATH,
    /** An off-mesh polygon could not be resolved to a connection. */
    UNRESOLVED_OFF_MESH_CONNECTION,
    /** A resolved off-mesh connection had unusable endpoints. */
    OFF_MESH_ENDPOINT,
    /** A traversal link exceeded the configured agent envelope. */
    TRAVERSAL_ENVELOPE,
    /** A path point could not be projected onto the final surface. */
    SURFACE_PROJECTION,
    /** Neighboring path points contained an unsupported height discontinuity. */
    VERTICAL_DISCONTINUITY,
    /** Final path assembly exhausted its output budget. */
    OUTPUT_POINT_BUDGET
}
