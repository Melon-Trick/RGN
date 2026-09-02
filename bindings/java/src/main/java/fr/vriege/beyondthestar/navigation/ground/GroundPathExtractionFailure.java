package fr.vriege.beyondthestar.navigation.ground;

/** Exact operation that prevented a polygon corridor from becoming an executable path. */
public enum GroundPathExtractionFailure {
    NONE,
    STRAIGHT_PATH_QUERY,
    STRAIGHT_PATH_PARTIAL,
    STRAIGHT_PATH_POINT_BUDGET,
    EMPTY_STRAIGHT_PATH,
    UNRESOLVED_OFF_MESH_CONNECTION,
    OFF_MESH_ENDPOINT,
    TRAVERSAL_ENVELOPE,
    SURFACE_PROJECTION,
    VERTICAL_DISCONTINUITY,
    OUTPUT_POINT_BUDGET
}
