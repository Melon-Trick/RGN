package fr.vriege.beyondthestar.navigation.query;

/** Stable option groups shared with native QueryFeature; order is ABI identity. */
public enum QueryFeature {
    /** Heuristic. */
    HEURISTIC,
    /** Heuristic weight. */
    HEURISTIC_WEIGHT,
    /** Connectivity. */
    CONNECTIVITY,
    /** Expansion budget. */
    EXPANSION_BUDGET,
    /** Partial path. */
    PARTIAL_PATH,
    /** Agent radius. */
    AGENT_RADIUS,
    /** Clearance preference. */
    CLEARANCE_PREFERENCE,
    /** Fixed traversal cost. */
    FIXED_TRAVERSAL_COST,
    /** Slope cost. */
    SLOPE_COST,
    /** Action cost. */
    ACTION_COST,
    /** Shortcut. */
    SHORTCUT,
    /** Subdivision smoothing. */
    SUBDIVISION_SMOOTHING,
    /** Post process cost tolerance. */
    POST_PROCESS_COST_TOLERANCE,
    /** Corridor sampling. */
    CORRIDOR_SAMPLING,
    /** Corridor capture. */
    CORRIDOR_CAPTURE,
    /** Trajectory speed. */
    TRAJECTORY_SPEED,
    /** Hierarchy. */
    HIERARCHY,
    /** Kinematic limits. */
    KINEMATIC_LIMITS,
    /** Heuristic callback. */
    HEURISTIC_CALLBACK,
    /** Traversal cost callback. */
    TRAVERSAL_COST_CALLBACK,
    /** Filter callback. */
    FILTER_CALLBACK,
    /** Observation. */
    OBSERVATION,
    /** Cancellation. */
    CANCELLATION,
    /** Deadline. */
    DEADLINE,
    /** Scratch admission. */
    SCRATCH_ADMISSION,
    /** Shared spatial filter, traversal cost and heuristic callbacks. */
    GENERIC_POLICY,
    /** Provider-owned fine graph for retained LPA*, D* Lite and flow fields. */
    RETAINED_FINE_ROUTING,
}
