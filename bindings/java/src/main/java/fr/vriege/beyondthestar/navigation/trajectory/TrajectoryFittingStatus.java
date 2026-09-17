package fr.vriege.beyondthestar.navigation.trajectory;

/** Detailed native fitting outcome, distinct from the plan's fallback policy. */
public enum TrajectoryFittingStatus {
    /** No fitting was attempted; inspect the MotionPlan status for the prerequisite failure. */
    NOT_ATTEMPTED,
    /** A complete curve passed the constraint checks. */
    SUCCESS,
    /** Invalid fitting configuration. */
    INVALID_SETTINGS,
    /** The supplied path cannot be fitted. */
    INVALID_PATH,
    /** No curve could be certified under the configured constraint and repair budget. */
    NO_COLLISION_FREE_CURVE,
    /** Adaptive sampling exhausted its configured budget. */
    SAMPLE_BUDGET_EXCEEDED,
    /** Host proposal failed, exceeded its envelope or violated the shared contract. */
    CUSTOM_SMOOTHING_FAILED,
    /** Unrecognized future native value; never implies success. */
    UNKNOWN;

    /**
     * Decodes explicit C values without relying on Java enum order.
     * @param value native fitting status
     * @return recognized status or UNKNOWN
     */
    public static TrajectoryFittingStatus fromNative(int value) {
        return switch (value) {
            case 0 -> NOT_ATTEMPTED;
            case 1 -> SUCCESS;
            case 2 -> INVALID_SETTINGS;
            case 3 -> INVALID_PATH;
            case 4 -> NO_COLLISION_FREE_CURVE;
            case 5 -> SAMPLE_BUDGET_EXCEEDED;
            case 6 -> CUSTOM_SMOOTHING_FAILED;
            default -> UNKNOWN;
        };
    }
}
