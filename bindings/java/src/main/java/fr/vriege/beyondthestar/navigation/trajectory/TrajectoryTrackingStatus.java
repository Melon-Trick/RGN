package fr.vriege.beyondthestar.navigation.trajectory;
/** Native maintenance decision; no automatic graph search is performed. */
public enum TrajectoryTrackingStatus {
    /** Existing curve and accepted target remain current. */
    CURRENT,
    /** Target accepted and curve atomically refitted. */
    RETARGETED,
    /** A new route is required; the curve was not replaced. */
    REPLAN_REQUIRED,
    /** Invalid observation or no update since reset. */
    INVALID;
}
