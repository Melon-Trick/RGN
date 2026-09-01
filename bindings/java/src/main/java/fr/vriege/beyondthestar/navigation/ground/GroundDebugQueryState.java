package fr.vriege.beyondthestar.navigation.ground;

/** Last completed Detour ground-query stage represented by a debug snapshot. */
public enum GroundDebugQueryState {
    /** No query has run on the mesh yet. */
    NONE,
    /** The requested start could not be projected onto the mesh. */
    START_PROJECTION_FAILED,
    /** The requested goal could not be projected onto the mesh. */
    GOAL_PROJECTION_FAILED,
    /** Detour could not construct a polygon corridor. */
    CORRIDOR_FAILED,
    /** Detour produced a corridor that does not reach the goal polygon. */
    CORRIDOR_PARTIAL,
    /** The caller's polygon budget was exhausted. */
    BUDGET_EXCEEDED,
    /** Corridor extraction succeeded but straight-path extraction failed. */
    PATH_EXTRACTION_FAILED,
    /** A complete route was extracted. */
    SUCCESS;

    static GroundDebugQueryState fromNative(int value) {
        if (value < 0 || value >= values().length) {
            throw new IllegalStateException("unknown native ground debug query state " + value);
        }
        return values()[value];
    }
}
